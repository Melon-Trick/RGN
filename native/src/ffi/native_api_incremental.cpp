#include <beyond_the_stars/ffi/copy_range.h>
#include <beyond_the_stars/ffi/native_api_topology_internal.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <utility>

#include "beyond_the_stars/ffi/native_api_internal.h"
#include "beyond_the_stars/ffi/owned_operation.h"
#include "beyond_the_stars/native_api.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsNavigationIncremental {
    std::shared_ptr<RetainedValue<NavigationIncrementalRoutes>> value;
};
struct BtsNavigationFlowField {
    NavigationFlowField value;
};
namespace {
BtsIncrementalInfo convertInfo(const NavigationIncrementalInfo& info) {
    return {sizeof(BtsIncrementalInfo),
            BTS_NATIVE_STRUCT_VERSION_1,
            static_cast<uint32_t>(info.status),
            0,
            info.generation,
            info.goal,
            info.nodeCount,
            info.portalCount,
            info.expandedNodes,
            info.reusedNodes,
            info.queuedNodes};
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_incremental_create(const BtsNavigationConnectivityGraph* graph,
                                  const BtsIncrementalSettings* settings,
                                  BtsNavigationIncremental** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null planner output");
    *output = nullptr;
    if (!validStructure(settings, offsetof(BtsIncrementalSettings, algorithm))
        || (settings->struct_size != offsetof(BtsIncrementalSettings, algorithm)
            && settings->struct_size < sizeof(*settings)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid incremental settings");
    const NavigationIncrementalSettings config{
        static_cast<std::size_t>(settings->maximum_nodes),
        static_cast<std::size_t>(settings->maximum_portals),
        static_cast<std::size_t>(settings->maximum_expansions),
        settings->struct_size >= sizeof(*settings)
            ? static_cast<IncrementalAlgorithm>(settings->algorithm)
            : IncrementalAlgorithm::reverseLpa};
    if (!config.valid() || config.maximumNodes != settings->maximum_nodes
        || config.maximumPortals != settings->maximum_portals
        || config.maximumExpansions != settings->maximum_expansions)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid incremental limits");
    return ownedOperation(graph, [&](auto& source) {
        auto planner = std::make_unique<BtsNavigationIncremental>();
        auto retained = std::shared_ptr<const NavigationConnectivityGraph>(graph->value, &source);
        planner->value = std::make_shared<RetainedValue<NavigationIncrementalRoutes>>(
            std::move(retained), config);
        *output = planner.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_incremental_destroy(BtsNavigationIncremental* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_incremental_refresh(
    BtsNavigationIncremental* value, uint64_t goal, BtsIncrementalInfo* info) {
    if (!validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid incremental info");
    return ownedOperation(value, [&](auto& planner) {
        (void)planner.refresh(goal);
        *info = convertInfo(planner.info());
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_incremental_find(BtsNavigationIncremental* value,
                                uint64_t start,
                                BtsNavigationCoarseRoute** route,
                                BtsIncrementalInfo* info) {
    if (!route)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null incremental route");
    *route = nullptr;
    if (!validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid incremental info");
    return ownedOperation(value, [&](auto& planner) {
        auto result = planner.find(start);
        *info = convertInfo(result.info);
        if (result.info.status == PathStatus::success) {
            auto owned = std::make_unique<BtsNavigationCoarseRoute>();
            owned->value = std::move(result.route);
            *route = owned.release();
        }
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_incremental_flow(BtsNavigationIncremental* value, BtsNavigationFlowField** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null flow output");
    *output = nullptr;
    return ownedOperation(value, [&](auto& planner) {
        auto owned = std::make_unique<BtsNavigationFlowField>();
        owned->value = planner.flowField();
        *output = owned.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_incremental_info(const BtsNavigationIncremental* value, BtsIncrementalInfo* info) {
    if (!validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid incremental info");
    return ownedOperation(value, [&](auto& planner) {
        *info = convertInfo(planner.info());
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_flow_destroy(BtsNavigationFlowField* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_flow_info(const BtsNavigationFlowField* value,
                                                             BtsIncrementalInfo* info) {
    if (!value || !validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid flow info");
    *info = convertInfo(value->value.info);
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_flow_copy_entries(
    const BtsNavigationFlowField* value, uint64_t first, uint64_t count, BtsFlowEntry* output) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null flow field");
    return protect([&] {
        return copyRange(
            std::span(value->value.entries), first, count, output, [](const auto& entry) {
                return BtsFlowEntry{entry.node,
                                    entry.next,
                                    entry.cost,
                                    convert(entry.direction),
                                    entry.reachable ? 1U : 0U,
                                    entry.portalIndex};
            });
    });
}
}
