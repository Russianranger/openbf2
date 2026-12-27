// [CHOSEN, not recovered] Exercise the shipped renderer's Terrain constructor and
// final release without a GPU. The fixture supplies empty listener lists and a
// pre-populated water shader directory so no device or game content is needed.
#include "RendDX9/RendDX9Base.h"
#include "RendDX9/Ra/RaShader.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <new>

namespace dice { namespace hfe {
class IBase;
namespace geom { IBase* createTerrain(unsigned int, IBase*); }
namespace dx9rend {
extern void *g_rendererBase, *g_renderQueues, *g_raShaderConstants;
void* rendererRenderPathSubobject();
struct RenderObserver : RenderPathListener {
    void onRenderPathActivated(int) override {}
    void onRenderPathDeactivated() override {}
    void onRenderPathChanged(int) override {}
    void onRenderPathNotification(int) override {}
    int getCurrentRenderPath() const override { return 0; }
    vc71::string getRenderPathListenerName() const override { return vc71::string(); }
};
}
} }
using namespace dice::hfe;
int main()
{
    struct { dx9rend::RendDX9Base base; void* listeners[8]; } storage{};
    auto& base = storage.base;
    dx9rend::g_rendererBase = &base;
    void* slot = dx9rend::rendererRenderPathSubobject();
    if (slot < storage.listeners || slot >= storage.listeners + 8) return 3;
    new(slot) dx9rend::RenderObserver;

    // Match the private device-lost list prefix in RendDX9Init.cpp.
    struct Node { Node *next, *prev; int priority; void* listener; } head{&head,&head,0,nullptr};
    struct List { void* owner; Node* head; unsigned size; unsigned char lost,dirty,pad[2]; };
    const List list{nullptr,&head,0,0,0,{}};
    std::memcpy(base.deviceLostList, &list, sizeof(list));
    dx9rend::renderPathListCtor(base.renderPathList);
    dx9rend::Ra::RaShaderTable shaders{};
    dx9rend::g_renderQueues = &shaders;
    unsigned constants[1024]{};
    dx9rend::g_raShaderConstants = constants;
    shaders.shaders.construct();
    for (auto name : {"water2d","waterdistant2d","watersurrounding2d"})
        vc71::mapInsert(shaders.shaders, 0x30, name);

    for (int i = 0; i < 100; ++i) {
        // Unsupported iid makes the real factory immediately release the object.
        if (geom::createTerrain(0xffffffffu, nullptr)) return 1;
        if (head.next != &head || head.prev != &head) return 2;
    }
    std::puts("Terrain construct and teardown passed 100 cycles");
}
