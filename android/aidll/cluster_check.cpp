// Exercise the pinned Thor engine's navigation reader with in-memory v5 data.
#include <cassert>
#include <cstdio>
#include <sstream>
#include <vector>
#include "IO/Stream/MemStream.h"
#define private public
#include "IO/File/File.h"
#undef private
#include "AI/AIDLL/AI/AIPathFinding/Cluster/ClusterGraph.h"

using namespace dice::hfe;

static bool load(ai::ClusterGraph& graph, const std::vector<unsigned int>& data)
{
    io::File file;
    // Transfer one owning reference to the production File wrapper.
    file.m_file = new io::MemStream;
    const auto bytes = data.size() * sizeof(unsigned int);
    assert(file.write(data.data(), bytes) == bytes);
    file.seek(io::SEEKORIGIN_BEGIN, 0);
    return graph.readFromFile(file, 1);
}

int main()
{
    ai::ClusterGraph graph;
    // v5, one 16-byte cluster, one polygon, no portals or costs.
    const std::vector<unsigned int> valid = {5, 1, 0, 1, 0, 0, 1, 0, 0, 0};
    assert(load(graph, valid) && graph.getNumberOfClusters() == 1);
    for (unsigned int n = 0; n < valid.size(); ++n)
    {
        assert(!load(graph, {valid.begin(), valid.begin() + n}));
        assert(graph.getNumberOfClusters() == 1);
    }
    for (const auto& change : std::vector<std::pair<unsigned int, unsigned int>>{
        {0, 4}, {1, 65536}, {2, ~0u}, {3, 2}, {4, 1u << 16},
        {6, 2}, {7, 1}, {8, ~0u}, {9, ~0u}})
    {
        auto bad = valid;
        bad[change.first] = change.second;
        assert(!load(graph, bad) && graph.getNumberOfClusters() == 1);
    }
    assert(load(graph, valid));
    graph.clean();
    graph.clean();
    assert(graph.getNumberOfClusters() == 0);
    std::puts("PASS: cluster import, truncation, bounds, replacement and repeated cleanup");
}
