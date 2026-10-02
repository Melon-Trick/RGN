#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/planning/native_incremental.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/world/topology/native_api_topology_internal.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnNavigationIncremental {
    std::shared_ptr<RetainedValue<NavigationIncrementalRoutes>> value;
};
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_incremental_create(const RgnNavigationConnectivityGraph* graph,
                                  const RgnIncrementalSettings* settings,
                                  RgnNavigationIncremental** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null planner output");
    *output = nullptr;
    const auto config = incrementalSettings(settings);
    if (!config)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid incremental settings");
    return ownedOperation(graph, [&](auto& source) {
        auto planner = std::make_unique<RgnNavigationIncremental>();
        auto retained = std::shared_ptr<const NavigationConnectivityGraph>(graph->value, &source);
        planner->value = std::make_shared<RetainedValue<NavigationIncrementalRoutes>>(
            std::move(retained), *config);
        *output = planner.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_incremental_destroy(RgnNavigationIncremental* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_incremental_refresh(
    RgnNavigationIncremental* value, uint64_t goal, RgnIncrementalInfo* info) {
    if (!validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid incremental info");
    return ownedOperation(value, [&](auto& planner) {
        (void)planner.refresh(goal);
        *info = incrementalInfo(planner.info());
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_incremental_find(RgnNavigationIncremental* value,
                                uint64_t start,
                                RgnNavigationCoarseRoute** route,
                                RgnIncrementalInfo* info) {
    if (!route)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null incremental route");
    *route = nullptr;
    if (!validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid incremental info");
    return ownedOperation(value, [&](auto& planner) {
        auto result = planner.find(start);
        *info = incrementalInfo(result.info);
        if (result.info.status == PathStatus::success) {
            auto owned = std::make_unique<RgnNavigationCoarseRoute>();
            owned->value = std::move(result.route);
            *route = owned.release();
        }
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_incremental_flow(RgnNavigationIncremental* value, RgnNavigationFlowField** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null flow output");
    *output = nullptr;
    return ownedOperation(value, [&](auto& planner) {
        auto owned = std::make_unique<RgnNavigationFlowField>();
        owned->value = planner.flowField();
        *output = owned.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_incremental_info(const RgnNavigationIncremental* value, RgnIncrementalInfo* info) {
    if (!validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid incremental info");
    return ownedOperation(value, [&](auto& planner) {
        *info = incrementalInfo(planner.info());
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_flow_destroy(RgnNavigationFlowField* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_flow_copy_positions(
    const RgnNavigationFlowField* value, uint64_t first, uint64_t count, RgnVec3* output) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null flow field");
    return protect([&] {
        return copyRange(
            std::span(value->value.entries), first, count, output, [](const auto& entry) {
                return convert(entry.position);
            });
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_flow_info(const RgnNavigationFlowField* value,
                                                             RgnIncrementalInfo* info) {
    if (!value || !validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid flow info");
    *info = incrementalInfo(value->value.info);
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_flow_copy_entries(
    const RgnNavigationFlowField* value, uint64_t first, uint64_t count, RgnFlowEntry* output) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null flow field");
    return protect([&] {
        return copyRange(
            std::span(value->value.entries), first, count, output, [](const auto& entry) {
                return RgnFlowEntry{entry.node,
                                    entry.next,
                                    entry.cost,
                                    convert(entry.direction),
                                    entry.reachable ? 1U : 0U,
                                    entry.portalIndex};
            });
    });
}
}
