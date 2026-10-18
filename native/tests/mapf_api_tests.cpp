#include <rgn/native_api.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void mixedRadiusEndpoints() {
    const float tiny = 0x1p-60F;
    for (int factor = 0; factor < 3; ++factor) {
        RgnNavigationConnectivityGraph* source{};
        require(rgn_navigation_connectivity_create(&source) == RGN_NAVIGATION_SUCCESS,
                "mixed MAPF graph");
        const std::unique_ptr<RgnNavigationConnectivityGraph,
                              decltype(&rgn_navigation_connectivity_destroy)>
            graph{source, &rgn_navigation_connectivity_destroy};
        const float x = -static_cast<float>(factor) * tiny;
        const std::array nodes{RgnNavigationTopologyNode{1, {{1, 0, 0}, {1, 0, 0}}},
                               RgnNavigationTopologyNode{2, {{x, 0, 0}, {x, 0, 0}}}};
        const RgnNavigationConnectivityInput input{sizeof(RgnNavigationConnectivityInput),
                                                   RGN_NATIVE_STRUCT_VERSION_1,
                                                   0,
                                                   RGN_CONNECTIVITY_EXPLICIT,
                                                   nodes.size(),
                                                   nodes.data(),
                                                   0,
                                                   nullptr};
        require(rgn_navigation_connectivity_rebuild(source, &input) == RGN_NAVIGATION_SUCCESS,
                "mixed MAPF stationary topology");
        RgnMapfSettings settings = RGN_MAPF_SETTINGS_INIT;
        RgnNavigationMapf* raw{};
        require(rgn_navigation_mapf_create(source, &settings, &raw) == RGN_NAVIGATION_SUCCESS,
                "mixed MAPF job");
        const std::unique_ptr<RgnNavigationMapf, decltype(&rgn_navigation_mapf_destroy)>
            job{raw, &rgn_navigation_mapf_destroy};
        const std::array agents{RgnMapfAgent{1, 1, 1, 1, 1}, RgnMapfAgent{2, 2, 2, tiny, 1}};
        for (const auto& agent : agents)
            require(rgn_navigation_mapf_add(raw, &agent) == RGN_NAVIGATION_SUCCESS,
                    "mixed MAPF body");
        require(rgn_navigation_mapf_execute(raw, 0) == RGN_NAVIGATION_SUCCESS,
                "mixed MAPF execution");
        RgnMapfInfo info = RGN_MAPF_INFO_INIT;
        const auto expected = factor < 2 ? RGN_PATH_NO_PATH : RGN_PATH_SUCCESS;
        require(rgn_navigation_mapf_info(raw, &info) == RGN_NAVIGATION_SUCCESS
                    && info.status == expected && info.route_count == (factor < 2 ? 0U : 2U),
                "MAPF keeps overlap/tangency closed and admits exact tiny clearance");
    }
}
} // namespace
int main() {
    try {
        mixedRadiusEndpoints();
        RgnMapfSettings settings = RGN_MAPF_SETTINGS_INIT;
        settings.maximum_time_steps = 8;
        RgnNavigationMapf* raw{};
        require(rgn_navigation_mapf_create(nullptr, &settings, &raw)
                        == RGN_NAVIGATION_INVALID_ARGUMENT
                    && !raw,
                "null graph");
        RgnNavigationConnectivityGraph* source{};
        require(rgn_navigation_connectivity_create(&source) == RGN_NAVIGATION_SUCCESS,
                "graph creation");
        auto graph = std::unique_ptr<RgnNavigationConnectivityGraph,
                                     decltype(&rgn_navigation_connectivity_destroy)>(
            source, &rgn_navigation_connectivity_destroy);
        const std::array<RgnNavigationTopologyNode, 2> nodes{
            {{1, {{0, 0, 0}, {0, 0, 0}}}, {2, {{2, 0, 0}, {2, 0, 0}}}}};
        const RgnNavigationTopologyPortal portal{1, 2, {0, 0, 0}, {2, 0, 0}, 0, 0, 77};
        RgnNavigationConnectivityInput input{sizeof(RgnNavigationConnectivityInput),
                                             RGN_NATIVE_STRUCT_VERSION_1,
                                             0,
                                             RGN_CONNECTIVITY_EXPLICIT,
                                             nodes.size(),
                                             nodes.data(),
                                             1,
                                             &portal};
        require(rgn_navigation_connectivity_rebuild(source, &input) == RGN_NAVIGATION_SUCCESS,
                "explicit topology");
        require(rgn_navigation_mapf_create(source, &settings, &raw) == RGN_NAVIGATION_SUCCESS,
                "job creation");
        auto job = std::unique_ptr<RgnNavigationMapf, decltype(&rgn_navigation_mapf_destroy)>(
            raw, &rgn_navigation_mapf_destroy);
        RgnMapfInfo info = RGN_MAPF_INFO_INIT;
        require(rgn_navigation_mapf_info(raw, &info) == RGN_NAVIGATION_NOT_READY,
                "unexecuted result");
        RgnMapfAgent agent{1, 1, 2, .2F, 2};
        require(rgn_navigation_mapf_add(raw, &agent) == RGN_NAVIGATION_SUCCESS, "agent admission");
        require(rgn_navigation_mapf_add(raw, &agent) == RGN_NAVIGATION_INVALID_ARGUMENT,
                "duplicate owner");
        require(rgn_navigation_mapf_execute(raw, -1) == RGN_NAVIGATION_INVALID_ARGUMENT,
                "invalid deadline");
        // A free routing objective must never turn a physical movement into a teleport.
        input.mode = RGN_CONNECTIVITY_WEIGHTED;
        require(rgn_navigation_connectivity_rebuild(source, &input) == RGN_NAVIGATION_SUCCESS,
                "weighted topology transport");
        RgnNavigationTopologyInfo topology = {
            sizeof(RgnNavigationTopologyInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0};
        require(rgn_navigation_connectivity_get_info(source, &topology) == RGN_NAVIGATION_SUCCESS,
                "weighted publication");
        const auto generation = topology.generation;
        input.mode = 3;
        require(rgn_navigation_connectivity_rebuild(source, &input)
                    == RGN_NAVIGATION_INVALID_ARGUMENT,
                "unknown cost mode");
        input.mode = RGN_CONNECTIVITY_WEIGHTED;
        input.maximum_connection_gap = 1;
        require(rgn_navigation_connectivity_rebuild(source, &input)
                    == RGN_NAVIGATION_INVALID_ARGUMENT,
                "explicit costs reject generated-portal gap");
        require(rgn_navigation_connectivity_get_info(source, &topology) == RGN_NAVIGATION_SUCCESS
                    && topology.generation == generation,
                "refused topology preserves published graph");
        graph.reset();
        require(rgn_navigation_mapf_execute(raw, 10) == RGN_NAVIGATION_SUCCESS,
                "retained source execution");
        require(rgn_navigation_mapf_info(raw, &info) == RGN_NAVIGATION_SUCCESS
                    && info.status == RGN_PATH_SUCCESS && info.route_count == 1
                    && info.sum_arrival_seconds == 1,
                "native metadata");
        RgnMapfRouteInfo route = RGN_MAPF_ROUTE_INFO_INIT;
        require(rgn_navigation_mapf_route_info(raw, 0, &route) == RGN_NAVIGATION_SUCCESS
                    && route.agent == 1 && route.arrival_seconds == 1 && route.step_count == 5,
                "route and dwell");
        std::vector<RgnTimedPoint> points(static_cast<std::size_t>(route.point_count));
        std::vector<RgnMapfStep> steps(static_cast<std::size_t>(route.step_count));
        require(rgn_navigation_mapf_copy_points(raw, 0, 0, route.point_count, points.data())
                    == RGN_NAVIGATION_SUCCESS,
                "points");
        require(rgn_navigation_mapf_copy_steps(raw, 0, 0, route.step_count, steps.data())
                    == RGN_NAVIGATION_SUCCESS,
                "steps");
        require(steps.front().from == 1 && steps.front().to == 2 && steps.front().portal_index == 0
                    && steps.back().from == 2 && steps.back().to == 2
                    && steps.back().portal_index == std::numeric_limits<std::uint64_t>::max()
                    && points.back().seconds == 2,
                "portal identity and waiting");
        require(rgn_navigation_mapf_copy_steps(
                    raw, 0, 0, std::numeric_limits<std::uint64_t>::max(), steps.data())
                        == RGN_NAVIGATION_INVALID_ARGUMENT
                    && steps.front().from == 1,
                "oversized range unchanged");
        require(rgn_navigation_mapf_copy_points(raw, 1, 0, 0, nullptr)
                    == RGN_NAVIGATION_INVALID_ARGUMENT,
                "route bounds");
        require(rgn_navigation_mapf_copy_points(raw, 0, route.point_count, 0, nullptr)
                    == RGN_NAVIGATION_SUCCESS,
                "empty terminal copy");
        require(rgn_navigation_mapf_execute(raw, 10) == RGN_NAVIGATION_INVALID_ARGUMENT,
                "one-shot execution");
        rgn_navigation_mapf_cancel(raw);
        rgn_navigation_mapf_cancel(nullptr);
        std::cout << "MAPF ABI contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
