// [TEMP] Calls the real map, island and polygon implementations linked from the AI objects.
#include "AI/AIDLL/AI/Main/AIPathfinding.h"
#include "AI/AIDLL/AI/AIPathFinding/Material/MaterialManager.h"
// Fixture data only: populate a one-leaf quad tree without needing proprietary map archives.
#define private public
#include "AI/AIDLL/AI/AIPathFinding/NavMesh/QuadTree.h"
#undef private
#if __has_include("AI/AIDLL/AI/AIUtils/ThorGroundOrders.h")
#include "AI/AIDLL/AI/AIUtils/ThorGroundOrders.h"
#define THOR_ROUTE_FIXTURE 1
#elif defined(BF2_PROJECT_REALITY)
#error Stage the Android PR routing hooks before running the fixture
#endif
#include <cassert>
#include <cstring>
#include <cstdio>
#include <limits>
using namespace dice::hfe;
using namespace dice::hfe::ai;

static QuadTree* square(unsigned int island, float offset, unsigned char material)
{
    QuadTree* tree = new QuadTree(island);
    tree->m_min = {offset - 4, -4}; tree->m_max = {offset + 4, 4}; tree->m_size = 8;
    tree->m_numberOfNodes = tree->m_numberOfPolygons = tree->m_numberOfNodePolygons = 1;
    tree->m_vertexCount = tree->m_vertexIndexCount = tree->m_numberOfNeighbours = 4;
    tree->m_nodes = new QuadTreeNode[1];
    tree->m_nodes[0].m_isLeaf = 1; tree->m_nodes[0].m_polygonCount = 1;
    tree->m_nodes[0].m_firstPolygon = 0;
    tree->m_nodePolygons = new unsigned int[1]{0};
    tree->m_polygons = new Polygon[1];
    tree->m_polygons[0].vertexCount = 4; tree->m_polygons[0].vertexOffset = 0;
    tree->m_polygons[0].m_material = material; tree->m_polygons[0].m_normal = {0, 1, 0};
    tree->m_vertices = new Vec3[4]{{offset - 3, 0, -3}, {offset - 3, 0, 3},
                                 {offset + 3, 0, 3}, {offset + 3, 0, -3}};
    tree->m_vertexIndices = new unsigned int[4]{0, 1, 2, 3};
    tree->m_neighbours = new unsigned int[4]{~0u, ~0u, ~0u, ~0u};
    return tree;
}

#ifdef THOR_ROUTE_FIXTURE
// Forward to the actual map without requiring the game singleton or its equipment tables.
struct TestLayer
{
    AIPathfinding::MapContainer& nav;
    MaterialManager* materials;
    bool isMapUsed(int map) const { return map == 0; }
    bool getPolygon(const Vec3& p, int map, unsigned& polygon, unsigned& island, int type) const
    {
        assert(map == 0 && type == 3);
        return nav.getPolygon(p, polygon, island, materials);
    }
    bool getMaterial(int, unsigned island, unsigned polygon, unsigned char& value) const
    {
        return nav.getMaterial(island, polygon, value);
    }
    bool isValidPosition(int, int, const Vec3& p, bool ignore) const
    {
        return nav.isValidPosition(p, materials, ignore);
    }
    bool findClosestValidPolygon(unsigned& polygon, unsigned& island, Vec3& result, int,
                                 const Vec3& from, const Vec3& to, unsigned steps, int) const
    {
        return nav.findClosestValidPolygon(polygon, island, result, from, to, steps, materials);
    }
};

static void testOrders(TestLayer layer)
{
    const Vec3 start = {0, 0, 0}, other = {12, 0, 0}, blocked = {20, 0, 0};
    const Vec3 edge = {6, 0, 0}, close = {1, 0, 0};
    const thor::GroundRoute<TestLayer> route(layer, 0, 3, start);
    const thor::GroundRoute<TestLayer> unmapped(layer, 0, 3, edge);
    assert(route.anchored() && route.accepts(close));
    assert(!unmapped.anchored() && !route.accepts(edge));
    assert(!route.accepts(other) && !route.accepts(blocked));
    assert(!thor::GroundRoute<TestLayer>(layer, 0, 3, blocked).anchored());
    assert(!thor::GroundRoute<TestLayer>(layer, 91, 3, start).anchored());
    assert(!route.accepts({std::numeric_limits<float>::quiet_NaN(), 0, 0}));
    Vec3 goal = other;
    int attempts = 0;
    auto miss = [&](Vec3& p) { ++attempts; p = other; };
    assert(route.capture(start, close, 4, miss, goal) && goal.x == 0 && attempts == 0);
    assert(route.capture(start, edge, 5, miss, goal) && goal.x == 2.25f && attempts == 8);
    assert(!route.capture(start, other, 2, miss, goal) && goal.x == 2.25f);
    assert(!route.capture(start, edge, 0, miss, goal));
    assert(route.capture(start, edge, 6, [](Vec3& p) { p = {2, 0, 1}; }, goal) && goal.z == 1);
    assert(!route.segment(other, edge, goal) && goal.z == 1);
    assert(!unmapped.segment(close, start, goal) && goal.z == 1);
    assert(route.firingPoint(edge, close, 2, 5, true, goal) && route.accepts(goal));
    assert(goal.x >= 1 && goal.x <= 3);
    assert(!route.firingPoint(other, close, 1, 4, false, goal));
    assert(!route.firingPoint(edge, start, 1, 6, false, goal));
    assert(thor::follow(layer, 0, 3, start, close, goal, true));
    assert(thor::follow(layer, 0, 3, start, other, goal, false)); // original accepts either island
    assert(!thor::follow(layer, 0, 3, start, other, goal, true));
    assert(route.accepts(goal) && goal.x > 0 && goal.x <= 3);
    assert(thor::follow(layer, -1, 3, start, other, goal, true));
    assert(!thor::follow(layer, 91, 3, start, other, goal, true) && goal.x == 0);
    assert(thor::follow(layer, 0, 3, edge, other, goal, true)); // no local anchor
    assert(!thor::follow(layer, 0, 3, edge, edge, goal, true) && goal.x == edge.x);
    std::puts("PASS: capture, scatter, indirect range, connected vehicle approach, original and no-anchor fallback");
}

static void testDrivers()
{
    assert(thor::effort(-1, 0, 0) == 1 && thor::effort(0, 0, -1) == 1);
    assert(!thor::blocked(false, 0, 0, 19) && !thor::blocked(false, -1, 0, 6.99));
    assert(thor::blocked(false, -1, 0.25f, 7) && !thor::blocked(false, 1, 0.26f, 7));
    assert(!thor::blocked(true, 1, 0, 3.99) && thor::blocked(true, 1, 0, 4));
    assert(thor::trafficLimit(99, true, 1, 1, 9, 0) == 0); // soldier directly ahead
    assert(thor::trafficLimit(99, true, 1, 9, 12, 3) == 9); // closing on convoy
    assert(thor::trafficLimit(99, false, 1, 1, 9, 0) == 99);
    assert(thor::trafficLimit(99, true, -1, 1, 9, 0) == 99);
    assert(thor::trafficLimit(99, true, 0.6f, 1, 9, 0) == 99);
    assert(thor::trafficLimit(99, true, 1, 1, 9, 10) == 99);
    assert(thor::trafficLimit(99, true, 1, 1, -5, 0) == 99);
    assert(thor::trafficLimit(-20, true, 1, 1, 10, 0) == -20);
    unsetenv("THOR_PR_MAP_COUNT");
    unsetenv("BF2_PORT_LOCAL_COOP");
    assert(thorcoop::seatConflict(1, 2, 0));
    setenv("BF2_PORT_LOCAL_COOP", "1", 1);
    assert(!thorcoop::seatConflict(1, 2, 0) && thorcoop::seatConflict(1, 2, 1));
    unsetenv("BF2_PORT_LOCAL_COOP");
    setenv("THOR_PR_MAP_COUNT", "2", 1);
    setenv("THOR_BOT_ROUTING", "1", 1);
    assert(thorcoop::assisted());
    assert(!thorcoop::seatConflict(1, 2, 0) && !thorcoop::seatConflict(2, 2, 1));
    assert(thorcoop::seatConflict(2, 1, 1));
    std::puts("PASS: signed input, progress thresholds, friendly traffic, local seat rules");
}

#endif

int main(int argc, char** argv)
{
#ifdef THOR_ROUTE_FIXTURE
    if (argc == 2) {
        // A fresh process for each test, just like the Android game activities.
        bool expected = std::strcmp(argv[1], "assisted") == 0;
        assert(expected || std::strcmp(argv[1], "original") == 0);
        assert(expected == thorcoop::assisted());
        return 0;
    }
#endif
    assert(argc == 1);
    const unsigned int invalid = std::numeric_limits<unsigned int>::max();
    MaterialManager materials;
    AIPathfinding::MapContainer map("recycling-regression", 0);
    assert(!map.isValidPosition({0, 0, 0}, &materials, invalid, false));
    assert(!map.isValidPosition({0, 0, 0}, &materials, 0u, false));
    map.m_quadTreeManager->m_quadTrees.push_back({square(0, 0, 1), nullptr});
    map.m_quadTreeManager->m_quadTrees.push_back({square(1, 20, 5), nullptr});
    assert(map.isValidPosition({0, 0, 0}, &materials, 0u, false));
    for (unsigned int index : {2u, 65535u, 0x80000000u, invalid})
    {
#if defined(BF2_PROJECT_REALITY)
        // PR rejects stale hints. BF2 retries without a hint.
        assert(!map.isValidPosition({0, 0, 0}, &materials, index, false));
        assert(!map.isValidPosition({20, 0, 0}, &materials, index, true));
#else
        assert(map.isValidPosition({0, 0, 0}, &materials, index, false));
        assert(!map.isValidPosition({40, 0, 0}, &materials, index, false));
        assert(!map.isValidPosition({20, 0, 0}, &materials, index, false));
        assert(map.isValidPosition({20, 0, 0}, &materials, index, true));
#endif
    }
    assert(!map.isValidPosition({20, 0, 0}, &materials, 0u, true)); // valid hint stays restricted
    assert(map.isValidPosition({20, 0, 0}, &materials, 1u, true));
    std::puts("PASS: empty, invalid and valid-island checks");
#ifdef THOR_ROUTE_FIXTURE
    map.m_quadTreeManager->m_quadTrees.push_back({square(2, 12, 1), nullptr});
    testOrders({map, &materials});
    testDrivers();
#endif
}
