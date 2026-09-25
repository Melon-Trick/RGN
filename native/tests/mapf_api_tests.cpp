#include <beyond_the_stars/native_api.h>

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
} // namespace
int main() {
    try {
        BtsMapfSettings settings = BTS_MAPF_SETTINGS_INIT;
        settings.maximum_time_steps = 8;
        BtsNavigationMapf* raw{};
        require(bts_navigation_mapf_create(nullptr, &settings, &raw)
                        == BTS_NAVIGATION_INVALID_ARGUMENT
                    && !raw,
                "null graph");
        BtsNavigationConnectivityGraph* source{};
        require(bts_navigation_connectivity_create(&source) == BTS_NAVIGATION_SUCCESS,
                "graph creation");
        auto graph = std::unique_ptr<BtsNavigationConnectivityGraph,
                                     decltype(&bts_navigation_connectivity_destroy)>(
            source, &bts_navigation_connectivity_destroy);
        const std::array<BtsNavigationTopologyNode, 2> nodes{
            {{1, {{0, 0, 0}, {0, 0, 0}}}, {2, {{2, 0, 0}, {2, 0, 0}}}}};
        const BtsNavigationTopologyPortal portal{1, 2, {0, 0, 0}, {2, 0, 0}, 0, 0, 77};
        BtsNavigationConnectivityInput input{sizeof(BtsNavigationConnectivityInput),
                                             BTS_NATIVE_STRUCT_VERSION_1,
                                             0,
                                             BTS_CONNECTIVITY_EXPLICIT,
                                             nodes.size(),
                                             nodes.data(),
                                             1,
                                             &portal};
        require(bts_navigation_connectivity_rebuild(source, &input) == BTS_NAVIGATION_SUCCESS,
                "explicit topology");
        require(bts_navigation_mapf_create(source, &settings, &raw) == BTS_NAVIGATION_SUCCESS,
                "job creation");
        auto job = std::unique_ptr<BtsNavigationMapf, decltype(&bts_navigation_mapf_destroy)>(
            raw, &bts_navigation_mapf_destroy);
        BtsMapfInfo info = BTS_MAPF_INFO_INIT;
        require(bts_navigation_mapf_info(raw, &info) == BTS_NAVIGATION_NOT_READY,
                "unexecuted result");
        BtsMapfAgent agent{1, 1, 2, .2F, 2};
        require(bts_navigation_mapf_add(raw, &agent) == BTS_NAVIGATION_SUCCESS, "agent admission");
        require(bts_navigation_mapf_add(raw, &agent) == BTS_NAVIGATION_INVALID_ARGUMENT,
                "duplicate owner");
        require(bts_navigation_mapf_execute(raw, -1) == BTS_NAVIGATION_INVALID_ARGUMENT,
                "invalid deadline");
        // A free routing objective must never turn a physical movement into a teleport.
        input.mode = BTS_CONNECTIVITY_WEIGHTED;
        require(bts_navigation_connectivity_rebuild(source, &input) == BTS_NAVIGATION_SUCCESS,
                "weighted topology transport");
        BtsNavigationTopologyInfo topology = {
            sizeof(BtsNavigationTopologyInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0};
        require(bts_navigation_connectivity_get_info(source, &topology) == BTS_NAVIGATION_SUCCESS,
                "weighted publication");
        const auto generation = topology.generation;
        input.mode = 3;
        require(bts_navigation_connectivity_rebuild(source, &input)
                    == BTS_NAVIGATION_INVALID_ARGUMENT,
                "unknown cost mode");
        input.mode = BTS_CONNECTIVITY_WEIGHTED;
        input.maximum_connection_gap = 1;
        require(bts_navigation_connectivity_rebuild(source, &input)
                    == BTS_NAVIGATION_INVALID_ARGUMENT,
                "explicit costs reject generated-portal gap");
        require(bts_navigation_connectivity_get_info(source, &topology) == BTS_NAVIGATION_SUCCESS
                    && topology.generation == generation,
                "refused topology preserves published graph");
        graph.reset();
        require(bts_navigation_mapf_execute(raw, 10) == BTS_NAVIGATION_SUCCESS,
                "retained source execution");
        require(bts_navigation_mapf_info(raw, &info) == BTS_NAVIGATION_SUCCESS
                    && info.status == BTS_PATH_SUCCESS && info.route_count == 1
                    && info.sum_arrival_seconds == 1,
                "native metadata");
        BtsMapfRouteInfo route = BTS_MAPF_ROUTE_INFO_INIT;
        require(bts_navigation_mapf_route_info(raw, 0, &route) == BTS_NAVIGATION_SUCCESS
                    && route.agent == 1 && route.arrival_seconds == 1 && route.step_count == 5,
                "route and dwell");
        std::vector<BtsTimedPoint> points(static_cast<std::size_t>(route.point_count));
        std::vector<BtsMapfStep> steps(static_cast<std::size_t>(route.step_count));
        require(bts_navigation_mapf_copy_points(raw, 0, 0, route.point_count, points.data())
                    == BTS_NAVIGATION_SUCCESS,
                "points");
        require(bts_navigation_mapf_copy_steps(raw, 0, 0, route.step_count, steps.data())
                    == BTS_NAVIGATION_SUCCESS,
                "steps");
        require(steps.front().from == 1 && steps.front().to == 2 && steps.front().portal_index == 0
                    && steps.back().from == 2 && steps.back().to == 2
                    && steps.back().portal_index == std::numeric_limits<std::uint64_t>::max()
                    && points.back().seconds == 2,
                "portal identity and waiting");
        require(bts_navigation_mapf_copy_steps(
                    raw, 0, 0, std::numeric_limits<std::uint64_t>::max(), steps.data())
                        == BTS_NAVIGATION_INVALID_ARGUMENT
                    && steps.front().from == 1,
                "oversized range unchanged");
        require(bts_navigation_mapf_copy_points(raw, 1, 0, 0, nullptr)
                    == BTS_NAVIGATION_INVALID_ARGUMENT,
                "route bounds");
        require(bts_navigation_mapf_copy_points(raw, 0, route.point_count, 0, nullptr)
                    == BTS_NAVIGATION_SUCCESS,
                "empty terminal copy");
        require(bts_navigation_mapf_execute(raw, 10) == BTS_NAVIGATION_INVALID_ARGUMENT,
                "one-shot execution");
        bts_navigation_mapf_cancel(raw);
        bts_navigation_mapf_cancel(nullptr);
        std::cout << "MAPF ABI contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
