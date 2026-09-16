#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/planning/search/navigation_path_heuristic_calculator.h>
#include <beyond_the_stars/planning/search/navigation_query_filter.h>

#include <array>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <queue>
#include <stdexcept>

#include "beyond_the_stars/planning/core/query_setup.h"

namespace {
using namespace beyond_the_stars;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class PlanarGrid final : public NavigationQueryFilter {
public:
    bool allow(const Volume&, Int3 from, Int3 to) const noexcept override {
        return from.z == 0 && to.z == 0 && to.x >= 0 && to.x < 10 && to.y >= 0 && to.y < 10;
    }
};
class HeuristicSpy final : public NavigationPathHeuristicCalculator {
public:
    mutable unsigned calls{};
    float estimate(Int3, Int3, float) const noexcept override {
        ++calls;
        return 100000;
    }
};
int shortestGrid(const std::array<bool, 100>& occupied, int start, int goal) {
    std::array<int, 100> distance;
    distance.fill(-1);
    distance[static_cast<std::size_t>(start)] = 0;
    std::queue<int> frontier;
    frontier.push(start);
    while (!frontier.empty()) {
        const int here = frontier.front();
        frontier.pop();
        if (here == goal)
            return distance[static_cast<std::size_t>(here)];
        for (const auto offset :
             std::array<Int3, 4>{{{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}}}) {
            const int x = here % 10 + offset.x, y = here / 10 + offset.y;
            if (x < 0 || x >= 10 || y < 0 || y >= 10)
                continue;
            const auto next = static_cast<std::size_t>(x) + 10U * static_cast<std::size_t>(y);
            if (occupied[next] || distance[next] >= 0)
                continue;
            distance[next] = distance[static_cast<std::size_t>(here)] + 1;
            frontier.push(static_cast<int>(next));
        }
    }
    return -1;
}
void volumeContract() {
    auto built = Volume::empty({{0, 0, 0}, {16, 16, 16}}, {1, 0, 8192});
    require(static_cast<bool>(built), "volume construction failed");
    std::array<bool, 100> occupied{};
    for (int y = 0; y < 9; ++y) {
        occupied[4U + 10U * static_cast<std::size_t>(y)] = true;
        built.volume->setOccupied(Int3{4, y, 0}, true);
    }
    QueryOptions options;
    options.search.algorithm = SearchAlgorithm::dijkstra;
    options.traversal.agentRadius = 0;
    options.search.connectivity = 6;
    options.postProcessing.shortcutPath = false;
    options.hierarchy.enabled = true;
    options.hierarchy.minimumDistanceVoxels = 1;
    options.policies.queryFilter = std::make_shared<PlanarGrid>();
    auto spy = std::make_shared<HeuristicSpy>();
    options.policies.heuristicCalculator = spy;
    for (bool edited : {false, true}) {
        if (edited) {
            occupied[44] = false;
            built.volume->setOccupied(Int3{4, 4, 0}, false);
        }
        for (bool reverse : {false, true}) {
            const Vec3 start = reverse ? Vec3{8.5F, 1.5F, .5F} : Vec3{1.5F, 1.5F, .5F};
            const Vec3 goal = reverse ? Vec3{1.5F, 1.5F, .5F} : Vec3{8.5F, 1.5F, .5F};
            const auto result =
                NavigationPlanner::findPath(*built.volume, start, goal, [&](QuerySetup& query) {
                    query.settings(options).algorithm(SearchAlgorithm::dijkstra);
                });
            if (result.status != PathStatus::success)
                std::cerr << result.message << " status=" << static_cast<int>(result.status)
                          << "\n";
            require(result.status == PathStatus::success,
                    "Dijkstra failed to find edited/reverse route");
            require(std::abs(result.path.length
                             - static_cast<float>(
                                 shortestGrid(occupied, reverse ? 18 : 11, reverse ? 11 : 18)))
                        < 1.e-4F,
                    "Dijkstra differs from independent unweighted grid oracle");
        }
    }
    require(spy->calls == 0, "Dijkstra consulted custom heuristic");
    options.search.maximumExpandedNodes = 1;
    require(
        NavigationPlanner::findPath(*built.volume, {1.5F, 1.5F, .5F}, {8.5F, 1.5F, .5F}, options)
                .status
            != PathStatus::success,
        "Dijkstra ignored expansion budget");
}
void providerContracts() {
    TriangleSoup floor(
        {{{0, 0, 0}, {10, 0, 0}, {10, 10, 0}}, {{0, 0, 0}, {10, 10, 0}, {0, 10, 0}}});
    SurfaceNavigationProvider surface;
    require(static_cast<bool>(surface.build(floor)), "surface build failed");
    QueryOptions options;
    options.search.algorithm = SearchAlgorithm::dijkstra;
    require(surface.findPath({1, 1, 0}, {9, 9, 0}, options).status == PathStatus::success,
            "surface Dijkstra failed");
#if defined(BEYONDTHESTARS_HAS_GROUND)
    GroundNavigationProvider ground;
    require(static_cast<bool>(ground.build(floor, {{0, 0, -1}, {10, 10, 2}})),
            "ground build failed");
    for (bool reverse : {false, true}) {
        const Vec3 start = reverse ? Vec3{8, 8, 0} : Vec3{2, 2, 0},
                   goal = reverse ? Vec3{2, 2, 0} : Vec3{8, 8, 0};
        require(ground.findPath(start, goal, options).status == PathStatus::success,
                "Ground Dijkstra failed");
    }
#endif
}
} // namespace
int main() {
    try {
        volumeContract();
        providerContracts();
        std::cout << "Dijkstra: independent BFS, reverse/edit, heuristic isolation, budgets and "
                     "providers passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
