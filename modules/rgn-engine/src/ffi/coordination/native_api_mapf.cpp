#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/world/topology/native_api_topology_internal.h> // IWYU pragma: keep
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/coordination/navigation_mapf.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <string_view>
#include <utility>

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnNavigationMapf {
    NavigationMapf value;
};
namespace {
template <typename Output, typename Member, typename Convert>
RgnNavigationStatus copyRouteRange(const RgnNavigationMapf* value,
                                   uint64_t route,
                                   uint64_t first,
                                   uint64_t count,
                                   Output* output,
                                   Member member,
                                   Convert convertValue) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null MAPF job");
    const auto* result = value->value.result();
    if (!result)
        return fail(RGN_NAVIGATION_NOT_READY, "MAPF result not completed");
    if (route >= result->routes.size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "MAPF route index out of range");
    return protect([&] {
        return copyRange(std::span(result->routes[static_cast<std::size_t>(route)].*member),
                         first,
                         count,
                         output,
                         convertValue);
    });
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_mapf_create(const RgnNavigationConnectivityGraph* graph,
                           const RgnMapfSettings* settings,
                           RgnNavigationMapf** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null MAPF output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid MAPF settings");
    const std::array counts{settings->maximum_agents,
                            settings->maximum_nodes,
                            settings->maximum_portals,
                            settings->maximum_time_steps,
                            settings->maximum_high_level_nodes,
                            settings->maximum_low_level_states,
                            settings->maximum_expansions,
                            settings->maximum_retained_steps};
    for (auto count : counts)
        if (count > std::numeric_limits<std::size_t>::max())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "MAPF limit exceeds size_t");
    NavigationMapfSettings config{static_cast<std::size_t>(counts[0]),
                                  static_cast<std::size_t>(counts[1]),
                                  static_cast<std::size_t>(counts[2]),
                                  static_cast<std::size_t>(counts[3]),
                                  static_cast<std::size_t>(counts[4]),
                                  static_cast<std::size_t>(counts[5]),
                                  static_cast<std::size_t>(counts[6]),
                                  static_cast<std::size_t>(counts[7]),
                                  settings->time_step_seconds};
    if (!config.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid MAPF limits");
    return ownedOperation(graph, [&](auto& source) {
        auto retained = std::shared_ptr<const NavigationConnectivityGraph>(graph->value, &source);
        *output = new RgnNavigationMapf{NavigationMapf{std::move(retained), config}};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_mapf_destroy(RgnNavigationMapf* value) {
    delete value;
}
void RGN_NATIVE_CALL rgn_navigation_mapf_cancel(RgnNavigationMapf* value) {
    if (value)
        value->value.cancel();
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_mapf_add(RgnNavigationMapf* value,
                                                            const RgnMapfAgent* agent) {
    if (!value || !agent)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid MAPF agent/job");
    return protect([&] {
        return value->value.add(
                   {agent->id, agent->start, agent->goal, agent->radius, agent->maximum_speed})
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                          "MAPF job closed, full or invalid agent");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_mapf_execute(RgnNavigationMapf* value,
                                                                double timeout_seconds) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null MAPF job");
    return protect([&] {
        return value->value.execute(timeout_seconds)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                          "MAPF already executed or invalid timeout");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_mapf_info(const RgnNavigationMapf* value,
                                                             RgnMapfInfo* info) {
    if (!value || !validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid MAPF info");
    const auto* result = value->value.result();
    if (!result)
        return fail(RGN_NAVIGATION_NOT_READY, "MAPF result not completed");
    *info = {sizeof(RgnMapfInfo),
             RGN_NATIVE_STRUCT_VERSION_1,
             static_cast<uint32_t>(result->info.status),
             0,
             result->info.generation,
             result->info.highLevelNodes,
             result->info.expandedStates,
             result->info.conflicts,
             result->routes.size(),
             result->info.sumArrivalSeconds};
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_mapf_route_info(const RgnNavigationMapf* value,
                                                                   uint64_t route,
                                                                   RgnMapfRouteInfo* info) {
    if (!value || !validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid MAPF route info");
    const auto* result = value->value.result();
    if (!result)
        return fail(RGN_NAVIGATION_NOT_READY, "MAPF result not completed");
    if (route >= result->routes.size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "MAPF route index out of range");
    const auto& path = result->routes[static_cast<std::size_t>(route)];
    *info = {sizeof(RgnMapfRouteInfo),
             RGN_NATIVE_STRUCT_VERSION_1,
             path.agent,
             path.arrivalSeconds,
             path.points.size(),
             path.steps.size()};
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_mapf_copy_points(const RgnNavigationMapf* value,
                                                                    uint64_t route,
                                                                    uint64_t first,
                                                                    uint64_t count,
                                                                    RgnTimedPoint* output) {
    return copyRouteRange(
        value, route, first, count, output, &NavigationMapfRoute::points, [](const auto& point) {
            return RgnTimedPoint{convert(point.position), 0, point.seconds};
        });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_mapf_copy_steps(const RgnNavigationMapf* value,
                                                                   uint64_t route,
                                                                   uint64_t first,
                                                                   uint64_t count,
                                                                   RgnMapfStep* output) {
    return copyRouteRange(
        value, route, first, count, output, &NavigationMapfRoute::steps, [](const auto& step) {
            return RgnMapfStep{
                step.from, step.to, step.portalIndex, step.beginSeconds, step.endSeconds};
        });
}
}
