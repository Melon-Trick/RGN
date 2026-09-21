#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/queries/navigation_reachability_query.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>

using namespace beyond_the_stars;
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void connectivity() {
    auto built = Volume::empty({{0, 0, 0}, {8, 4, 4}}, {.5F, 0, 32768});
    check(static_cast<bool>(built), "volume");
    for (int y = 0; y < built.volume->dimensions().y; ++y)
        for (int z = 0; z < built.volume->dimensions().z; ++z)
            check(built.volume->setOccupied(Int3{8, y, z}, true), "wall");
    QueryOptions query;
    query.search.allowPartial = true;
    const Vec3 start{1.25F, 1.25F, 1.25F}, goal{6.25F, 1.25F, 1.25F};
    const auto partial = NavigationPlanner::findPath(*built.volume, start, goal, query);
    check(partial.status == PathStatus::partial, "fixture must produce a partial route");
    check(!NavigationReachabilityQuery::pathLength(*built.volume, start, goal, query),
          "partial route must not certify the requested destination as reachable");
    check(NavigationReachabilityQuery::randomPoints(
              *built.volume, start, {{5, 1, 1}, {7, 3, 3}}, 4, query)
              .empty(),
          "partial route must not admit disconnected samples");
}
void sampling() {
    Path path;
    path.points = {{{100000000.F, 0, 0}}, {{100000016.F, 0, 0}}};
    const auto points = NavigationReachabilityQuery::samplePath(path, 1);
    check(points.size() == 17 && points.front() == path.points.front().position
              && points.back() == path.points.back().position,
          "sampling must terminate below coordinate precision and preserve endpoints");
    for (const auto point : points)
        check(point.finite(), "finite sampling output");
    check(points == NavigationReachabilityQuery::samplePath(path, 1, 17), "bounded parity");
    for (const auto quota : {0U, 1U, 16U}) {
        bool refused{};
        try {
            (void)NavigationReachabilityQuery::samplePath(path, 1, quota);
        } catch (const std::length_error&) {
            refused = true;
        }
        check(refused, "insufficient output quota must fail before allocating samples");
    }
    path.points = {{{0, 0, 0}}, {{.25F, 0, 0}}, {{.25F, 0, 0}}, {{.25F, .75F, 0}}};
    const auto corner = NavigationReachabilityQuery::samplePath(path, .5F, 3);
    check(corner.size() == 3 && corner[1] == Vec3{.25F, .25F, 0}
              && corner.back() == path.points.back().position,
          "arc distance must carry across duplicate points and corners");
}
} // namespace
int main(int argc, char** argv) {
    try {
        if (argc > 1 && std::string_view(argv[1]) == "sampling")
            sampling();
        else
            connectivity();
        std::cout << "Reachability contract passed\n";
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
