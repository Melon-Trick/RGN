#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <exception>
#include <iostream>
#include <stdexcept>
#include <utility>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/query_options.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void verify(float scale) {
    const float extent = 24 * scale;
    auto built = Volume::empty({{-extent, -extent, -extent}, {extent, extent, extent}}, {scale, 0});
    require(static_cast<bool>(built), "volume");
    QueryOptions options;
    options.traversal.agentRadius = 4.8F * scale;
    Vec3 start{-6 * scale, 0, 0}, goal{6 * scale, 0, 0};
    for (int direction = 0; direction < 2; ++direction) {
        require(NavigationPathPostProcessor::evaluateSegment(*built.volume, start, start, options)
                    .valid,
                "stationary support must probe beyond body radius");
        require(
            NavigationPathPostProcessor::evaluateSegment(*built.volume, start, goal, options).valid,
            "free segment must probe beyond body radius");
        for (const auto algorithm :
             {SearchAlgorithm::aStar, SearchAlgorithm::thetaStar, SearchAlgorithm::lazyThetaStar}) {
            options.search.algorithm = algorithm;
            require(
                static_cast<bool>(NavigationPlanner::findPath(*built.volume, start, goal, options)),
                "large body route in empty space");
        }
        std::swap(start, goal);
    }
    require(built.volume->setOccupied({{-scale, -extent, -extent}, {scale, extent, extent}}, true)
                > 0,
            "edited separating obstacle");
    for (int direction = 0; direction < 2; ++direction) {
        require(!NavigationPathPostProcessor::evaluateSegment(*built.volume, start, goal, options)
                     .valid,
                "probing farther never permits obstacle penetration");
        const Vec3 nearWall{2 * scale, 0, 0};
        require(!NavigationPathPostProcessor::evaluateSegment(
                     *built.volume, nearWall, nearWall, options)
                     .valid,
                "stationary body overlapping obstacle remains forbidden");
        std::swap(start, goal);
    }
    std::cout << "large_body scale=" << scale << " radius=" << options.traversal.agentRadius
              << " passed\n";
}
} // namespace
int main() {
    try {
        for (const float scale : {.03125F, .25F, 4.F})
            verify(scale);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
