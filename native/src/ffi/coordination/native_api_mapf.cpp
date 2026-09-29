#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/world/topology/native_api_topology_internal.h> // IWYU pragma: keep
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/coordination/navigation_mapf.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <string_view>
#include <utility>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsNavigationMapf {
    NavigationMapf value;
};
namespace {
template <typename Output, typename Member, typename Convert>
BtsNavigationStatus copyRouteRange(const BtsNavigationMapf* value,
                                   uint64_t route,
                                   uint64_t first,
                                   uint64_t count,
                                   Output* output,
                                   Member member,
                                   Convert convertValue) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null MAPF job");
    const auto* result = value->value.result();
    if (!result)
        return fail(BTS_NAVIGATION_NOT_READY, "MAPF result not completed");
    if (route >= result->routes.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "MAPF route index out of range");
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
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_mapf_create(const BtsNavigationConnectivityGraph* graph,
                           const BtsMapfSettings* settings,
                           BtsNavigationMapf** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null MAPF output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid MAPF settings");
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
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "MAPF limit exceeds size_t");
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
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid MAPF limits");
    return ownedOperation(graph, [&](auto& source) {
        auto retained = std::shared_ptr<const NavigationConnectivityGraph>(graph->value, &source);
        *output = new BtsNavigationMapf{NavigationMapf{std::move(retained), config}};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_mapf_destroy(BtsNavigationMapf* value) {
    delete value;
}
void BTS_NATIVE_CALL bts_navigation_mapf_cancel(BtsNavigationMapf* value) {
    if (value)
        value->value.cancel();
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_add(BtsNavigationMapf* value,
                                                            const BtsMapfAgent* agent) {
    if (!value || !agent)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid MAPF agent/job");
    return protect([&] {
        return value->value.add(
                   {agent->id, agent->start, agent->goal, agent->radius, agent->maximum_speed})
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                          "MAPF job closed, full or invalid agent");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_execute(BtsNavigationMapf* value,
                                                                double timeout_seconds) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null MAPF job");
    return protect([&] {
        return value->value.execute(timeout_seconds)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                          "MAPF already executed or invalid timeout");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_info(const BtsNavigationMapf* value,
                                                             BtsMapfInfo* info) {
    if (!value || !validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid MAPF info");
    const auto* result = value->value.result();
    if (!result)
        return fail(BTS_NAVIGATION_NOT_READY, "MAPF result not completed");
    *info = {sizeof(BtsMapfInfo),
             BTS_NATIVE_STRUCT_VERSION_1,
             static_cast<uint32_t>(result->info.status),
             0,
             result->info.generation,
             result->info.highLevelNodes,
             result->info.expandedStates,
             result->info.conflicts,
             result->routes.size(),
             result->info.sumArrivalSeconds};
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_route_info(const BtsNavigationMapf* value,
                                                                   uint64_t route,
                                                                   BtsMapfRouteInfo* info) {
    if (!value || !validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid MAPF route info");
    const auto* result = value->value.result();
    if (!result)
        return fail(BTS_NAVIGATION_NOT_READY, "MAPF result not completed");
    if (route >= result->routes.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "MAPF route index out of range");
    const auto& path = result->routes[static_cast<std::size_t>(route)];
    *info = {sizeof(BtsMapfRouteInfo),
             BTS_NATIVE_STRUCT_VERSION_1,
             path.agent,
             path.arrivalSeconds,
             path.points.size(),
             path.steps.size()};
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_copy_points(const BtsNavigationMapf* value,
                                                                    uint64_t route,
                                                                    uint64_t first,
                                                                    uint64_t count,
                                                                    BtsTimedPoint* output) {
    return copyRouteRange(
        value, route, first, count, output, &NavigationMapfRoute::points, [](const auto& point) {
            return BtsTimedPoint{convert(point.position), 0, point.seconds};
        });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_copy_steps(const BtsNavigationMapf* value,
                                                                   uint64_t route,
                                                                   uint64_t first,
                                                                   uint64_t count,
                                                                   BtsMapfStep* output) {
    return copyRouteRange(
        value, route, first, count, output, &NavigationMapfRoute::steps, [](const auto& step) {
            return BtsMapfStep{
                step.from, step.to, step.portalIndex, step.beginSeconds, step.endSeconds};
        });
}
}
