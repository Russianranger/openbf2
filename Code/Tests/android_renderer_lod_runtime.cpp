// Linked-image ARM64 regression: no renderer initialization, GPU or game data.
// Uses the production registry, templates and LOD methods. Synthetic loaded
// vectors only supply the bounded post-load state normally created by readLods.
#include "Core/ConsoleObjects.h"
#include "Geom/GeometryTemplateManager.h"
#include "Geom/StaticMeshTemplate.h"
#include "Geom/StaticMesh.h"
#include "Geom/SkinnedMeshTemplate.h"
#include "Geom/NameTagRenderer.h"
#include "RendDX9/Texture.h"
#include "RendDX9/RendDX9Base.h"
#include "../RendDX9Abi/BfMemory.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <new>

namespace dice { namespace hfe { namespace geom {
IBase* createGeometryTemplateManager(unsigned int, IBase*);
bool registerGeometryTemplateConsoleObjects();
bool unregisterGeometryTemplateConsoleObjects();
}}}

using namespace dice::hfe;
using namespace dice::hfe::geom;
static unsigned checks;
static void check(bool ok, const char* message) {
    ++checks;
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
}
template<class T> static T* make() {
    void* p = renddx9abi::engineAlloc(sizeof(T));
    std::memset(p, 0, sizeof(T));
    return new (p) T;
}
template<class T> static T* allocate(vc71::vector_layout& vector, unsigned count) {
    vector.alloc = 0;
    vector.first = static_cast<char*>(renddx9abi::engineAlloc(count * sizeof(T)));
    std::memset(vector.first, 0, count * sizeof(T));
    vector.last = vector.end = vector.first + count * sizeof(T);
    return reinterpret_cast<T*>(vector.first);
}
static float pending(MeshTemplate* mesh, unsigned geom, unsigned lod) {
    const vc71::vector_layout* inner = reinterpret_cast<const vc71::vector_layout*>(mesh->m_lodDistances.first);
    return reinterpret_cast<const float*>(inner[geom].first)[lod];
}
static void execute(ConsoleObjects& registry, const char* geom, const char* lod, const char* value) {
    ConsoleObject* binding = registry.getConsoleObject("GeometryTemplate", "setSubGeometryLodDistance");
    check(binding != 0, "active LOD console binding");
    check(binding->getMinNoArgs() == 3 && binding->getMaxNoArgs() == 3,
          "LOD binding accepts exactly geom, lod and distance");
    std::string args[] = { geom, lod, value };
    binding->execute(args, 3);
}
static void cleanupChecks(void* renderer) {
    // Minimal inactive listener list, matching RendDX9Init.cpp's private structs.
    // No GPU methods or renderer activation are called in this fixture.
    struct Node { Node* next; Node* prev; dx9rend::RenderPathListener* listener; };
    struct List { int activeRenderPath; void* nodeOwner; Node* head; unsigned size; unsigned char changed; };
    dx9rend::RendDX9Base base{};
    Node head{&head, &head, 0};
    List list{0, 0, &head, 0, 0};
    std::memcpy(base.renderPathList, &list, sizeof(list));
    auto** baseSlot = reinterpret_cast<void**>(dlsym(renderer, "_ZN4dice3hfe7dx9rend14g_rendererBaseE"));
    check(baseSlot != 0, "renderer base symbol");
    *baseSlot = &base;
    for (unsigned i = 0; i < 32; ++i) {
        auto* name = make<NameTagRenderer>();
        name->~NameTagRenderer();
        renddx9abi::engineFree(name);
    }
    auto* instances = reinterpret_cast<int*>(dlsym(renderer, "_ZN4dice3hfe4geom15NameTagRenderer15s_instanceCountE"));
    check(instances && *instances == 0, "32 native name-tag sentinel teardown cycles");
    *baseSlot = 0;

    for (unsigned water = 0; water != 2; ++water) {
    auto* owner = make<StaticMeshTemplate>();
    owner->m_isWater = water;
    auto* material = make<StaticMeshMaterial>();
    dx9rend::EngineTexture texture{};
    texture.refCount = 2; // Fixture retains the second reference.
    auto*& cube = *reinterpret_cast<dx9rend::EngineTexture**>(
        dx9rend::Ra::raMaterialFieldBytes(material->m_parameters, 0x120));
    cube = &texture;
    vc71::vector_layout materials{};
    materials.first = reinterpret_cast<char*>(material);
    materials.last = materials.end = materials.first + sizeof(*material);
    auto* mesh = staticMeshConstruct(renddx9abi::engineAlloc(sizeof(StaticMesh)), owner);
    mesh->m_dword310 = reinterpret_cast<unsigned char*>(&materials);
    owner->m_instances.insert(reinterpret_cast<uintptr_t>(mesh));
    mesh->addRef();
    check(mesh->release() == 1, "real StaticMesh non-final release");
    check(mesh->release() == 0, "real StaticMesh deleting-vtable release");
    check(water ? (!cube && texture.refCount == 1) : (cube == &texture && texture.refCount == 2),
          "only water meshes release the native material CubeMap slot");
    check(owner->m_instances.size == 0, "real StaticMesh unregisters its instance");
    cube = 0; // A non-water fixture's deliberately supplied slot remains fixture-owned.
    material->destroy(1);
    check(owner->release() == 0, "water template release");
    }
}
int main() {
    void* renderer = dlopen("libRendDX9.so", RTLD_NOW | RTLD_GLOBAL);
    check(renderer != 0, dlerror());
    ConsoleObjects registry;
    auto** registrySlot = reinterpret_cast<ConsoleObjects**>(dlsym(renderer, "_ZN4dice3hfe18mainConsoleObjectsE"));
    auto** managerSlot = reinterpret_cast<IBase**>(dlsym(renderer, "_ZN4dice3hfe4geom25g_GeometryTemplateManagerE"));
    check(registrySlot && managerSlot, "renderer-owned registry globals");
    *registrySlot = &registry;
    auto* manager = static_cast<IGeometryTemplateManager*>(createGeometryTemplateManager(1, 0));
    *managerSlot = manager;
    check(registerGeometryTemplateConsoleObjects(), "register production console bindings");
    check(!registry.getConsoleObject("GeometryTemplate", "setSubGeometryLodDistance"),
          "LOD binding inactive without a selected template");

    auto* staticMesh = make<StaticMeshTemplate>();
    manager->setActive(staticMesh);
    execute(registry, "0", "2", "123.5");
    check(pending(staticMesh, 0, 2) == 123.5f, "static pending distance from console");
    check(staticMesh->getLodDistance(0, 0) == -1.f, "static unloaded getter");
    auto* staticGeom = allocate<StaticMeshGeom>(staticMesh->m_geoms, 1);
    allocate<int>(staticMesh->m_geomInts, 1)[0] = 1;
    auto* staticDistances = allocate<float>(staticGeom->lodDistances, 2);
    allocate<StaticMeshLod>(staticGeom->lods, 2);
    staticDistances[0] = 25.f; staticDistances[1] = 50.f;
    execute(registry, "0", "2", "88");
    check(staticMesh->getLodDistance(0, 1) == 88.f, "static loaded distance honors skipped LOD");
    manager->setActive(0);
    check(staticMesh->release() == 0, "static template nested native-vector teardown");

    auto* skinned = make<SkinnedMeshTemplate>();
    manager->setActive(skinned);
    execute(registry, "2", "3", "156.25");
    check(pending(skinned, 2, 3) == 156.25f, "skinned pending distance from console");
    check(pending(skinned, 2, 0) == 0.f && pending(skinned, 2, 2) == 0.f,
          "skinned pending gaps are zero filled");
    check(skinned->getLodDistance(0, 0) == -1.f, "skinned unloaded getter");
    auto* before = skinned->m_lodDistances.first;
    skinned->setLodDistance(-1, 0, 1.f);
    skinned->setLodDistance(0, -1, 1.f);
    skinned->setLodDistance(0, 0, -1.f);
    check(skinned->m_lodDistances.first == before && pending(skinned, 2, 3) == 156.25f,
          "negative skinned settings leave pending state intact");
    // readLods stores a LOD-vector and distance-vector per geometry.
    auto* loaded = allocate<vc71::vector_layout>(skinned->m_vector0DC, 2);
    auto* distances = allocate<float>(loaded[1], 2);
    allocate<int>(skinned->m_geomInts, 1)[0] = 1;
    distances[0] = 25.f; distances[1] = 50.f;
    execute(registry, "0", "2", "99.25");
    check(skinned->getLodDistance(0, 1) == 99.25f, "skinned loaded skipped-LOD offset");
    skinned->setLodDistance(0, 0, 700.f);
    skinned->setLodDistance(1, 1, 700.f);
    skinned->setLodDistance(0, 3, 700.f);
    check(distances[0] == 25.f && distances[1] == 99.25f,
          "skipped and out-of-range loaded LODs leave values intact");
    execute(registry, "0", "1", "0");
    check(skinned->getLodDistance(0, 0) == 0.f, "zero is a valid loaded switch distance");
    // MeshTemplate owns its base vectors; this fixture owns the synthesized
    // skinned derived geometry vector (the ordinary loader has its own lifetime).
    renddx9abi::engineFree(distances);
    renddx9abi::engineFree(loaded);
    skinned->m_vector0DC.first = skinned->m_vector0DC.last = skinned->m_vector0DC.end = 0;
    skinned->m_instances.destroy();
    manager->setActive(0);
    check(skinned->release() == 0, "skinned base pending-vector teardown");
    check(unregisterGeometryTemplateConsoleObjects(), "unregister production bindings");
    *registrySlot = 0;
    *managerSlot = 0;
    check(manager->release() == 0, "manager teardown");
    cleanupChecks(renderer);
    std::printf("PASS: %u linked renderer LOD/cleanup checks\n", checks);
}
