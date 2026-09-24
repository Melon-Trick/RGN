#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

using namespace beyond_the_stars;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void check(float scale) {
    auto built = Volume::empty({{0, 0, 0}, {32 * scale, 32 * scale, 16 * scale}}, {scale, 0});
    require(static_cast<bool>(built), "volume");
    QueryOptions options;
    options.traversal.agentRadius = scale * .2F;
    const Vec3 start = Vec3{3.25F, 4.25F, 5.25F} * scale;
    const std::array targets{Vec3{24.25F, 19.25F, 9.25F} * scale,
                             Vec3{22.25F, 11.25F, 5.25F} * scale};
    for (const auto goal : targets) {
        const auto forward =
            NavigationPathPostProcessor::evaluateSegment(*built.volume, start, goal, options);
        const auto backward =
            NavigationPathPostProcessor::evaluateSegment(*built.volume, goal, start, options);
        const auto middle = lerp(start, goal, .37F);
        const auto first =
            NavigationPathPostProcessor::evaluateSegment(*built.volume, start, middle, options);
        const auto last =
            NavigationPathPostProcessor::evaluateSegment(*built.volume, middle, goal, options);
        require(forward.valid && backward.valid && first.valid && last.valid, "supported segments");
        const auto length = distance(start, goal);
        std::cout << "scale=" << scale << " length=" << length << " cost=" << forward.cost << '\n';
        require(std::abs(forward.cost - length) <= length * 1.e-6F,
                "unweighted any-angle cost must be geometric length, not voxel stair length");
        require(std::abs(backward.cost - length) <= length * 1.e-6F
                    && std::abs(first.cost + last.cost - length) <= length * 1.e-6F,
                "geometric cost must be direction- and subdivision-independent");
        auto weighted = options;
        weighted.traversal.fixedTraversalCost = 100 * scale;
        const auto priced =
            NavigationPathPostProcessor::evaluateSegment(*built.volume, start, goal, weighted);
        require(priced.valid && priced.cost > length * 2,
                "explicit per-voxel pricing remains active");
        for (const auto algorithm : {SearchAlgorithm::thetaStar, SearchAlgorithm::lazyThetaStar}) {
            auto query = options;
            query.search.algorithm = algorithm;
            query.search.allowPartial = false;
            query.search.maximumExpandedNodes = 128;
            query.hierarchy.enabled = false;
            for (const bool reverse : {false, true}) {
                const auto path = NavigationPlanner::findPath(
                    *built.volume, reverse ? goal : start, reverse ? start : goal, query);
                require(path.status == PathStatus::success,
                        "diagonal search within its unchanged budget");
                require(NavigationPathPostProcessor::validate(path.path, *built.volume, query),
                        "any-angle shortcut must retain full body validation");
                std::cout << "algorithm=" << static_cast<int>(algorithm) << " reverse=" << reverse
                          << " expanded=" << path.path.expandedNodes << '\n';
            }
        }
    }
}
} // namespace
int main() {
    try {
        for (const float scale : {.03125F, 1.F, 16.F})
            check(scale);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
