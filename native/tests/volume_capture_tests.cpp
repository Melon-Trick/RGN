#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_graph.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <ratio>
#include <stdexcept>
#include <string_view>

#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/world/volume/volume_build_settings.h"

using namespace beyond_the_stars;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void capture(int side, bool edited) {
    VolumeBuildSettings build;
    build.voxelSize = 1;
    auto volume =
        Volume::empty(
            {{}, {static_cast<float>(side), static_cast<float>(side), static_cast<float>(side)}},
            build)
            .volume;
    require(static_cast<bool>(volume), "volume creation");
    const int wallCell = side / 2;
    if (edited)
        (void)volume->setOccupied({{static_cast<float>(wallCell), 0, 0},
                                   {static_cast<float>(wallCell + 1),
                                    static_cast<float>(side - 2),
                                    static_cast<float>(side)}},
                                  true);
    VolumeNavigationProvider provider(volume);
    QueryOptions query;
    query.search.algorithm = SearchAlgorithm::dijkstra;
    query.search.connectivity = 6;
    query.search.allowPartial = false;
    query.traversal.agentRadius = .1F;
    query.traversal.clearanceWeight = 0;
    const auto memory = std::make_shared<RetainedMemoryBudget>(std::size_t{512} * 1024 * 1024);
    query.execution.memoryBudget = memory;
    NavigationIncrementalSettings limits;
    const auto dimensions = volume->dimensions();
    const auto count = static_cast<std::size_t>(dimensions.x)
                       * static_cast<std::size_t>(dimensions.y)
                       * static_cast<std::size_t>(dimensions.z);
    limits.nodes(count).portals(count * 6).memory(memory);
    const auto before = volume->clearanceFieldStats().queryCount;
    const auto start = std::chrono::steady_clock::now();
    auto result = provider.captureRoutingGraph(query, limits);
    const auto elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    require(result.status == PathStatus::success && result.graph, "bounded capture succeeds");
    const auto queries = volume->clearanceFieldStats().queryCount - before;
    std::cout << "side=" << side << ",edited=" << edited
              << ",nodes=" << result.graph->nodes().size()
              << ",portals=" << result.graph->portals().size() << ",clearance_queries=" << queries
              << ",capture_ms=" << elapsed << ",retained_bytes=" << memory->used() << '\n';
    require(memory->used() > 0 && memory->used() <= memory->maximum(),
            "capture accounts for retained graph storage");
    require(queries <= count,
            "body clearance must be certified once per cell, not per incident edge");
    // Ordinary domain neighbour enumeration independently checks the captured directed topology.
    std::size_t portalIndex{};
    for (const auto& node : result.graph->nodes()) {
        const auto cell = volume->worldToVoxel(node.bounds.center());
        require(cell.has_value(), "captured cell resolves");
        std::array<Int3, 26> storage;
        const auto neighbours = volume->freeNeighbours(*cell, storage, 6, .1F);
        std::size_t edges{};
        const auto portals = result.graph->portals();
        while (portalIndex < portals.size() && portals[portalIndex].from == node.id) {
            require(volume->worldToVoxel(portals[portalIndex].entry) == neighbours[edges],
                    "directed edge order and target match ordinary enumeration");
            ++portalIndex;
            ++edges;
        }
        require(edges == neighbours.size(), "captured edges match ordinary neighbour semantics");
    }
    result.graph.reset();
    require(memory->used() == 0, "releasing graph returns all capture storage to the ledger");
    const auto exhausted = std::make_shared<RetainedMemoryBudget>(1);
    query.execution.memoryBudget = exhausted;
    limits.memory(exhausted);
    const auto refused = provider.captureRoutingGraph(query, limits);
    require(refused.status == PathStatus::budgetExceeded && !refused.graph,
            "insufficient memory refuses capture atomically");
    require(exhausted->used() == 0, "refused capture releases all storage");
}
} // namespace
int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--large") {
            capture(64, false);
            capture(64, true);
            return 0;
        }
        capture(8, false);
        capture(8, true);
        capture(24, false);
        capture(24, true);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
