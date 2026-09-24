#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <exception>
#include <iostream>
#include <stdexcept>

#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/query_options.h"

using namespace beyond_the_stars;
int main() {
    try {
        for (const float scale : {.03125F, 1.F, 16.F}) {
            auto built = Volume::empty({Vec3{-12, -8, -3} * scale, Vec3{12, 8, 3} * scale},
                                       {.5F * scale, 0});
            if (!built)
                throw std::runtime_error("volume");
            NavigationCongestion traffic(NavigationCongestionSettings{}.blend(1).penalty(100));
            if (!traffic.advance(
                    {navigation_domains::volume, built.volume->id(), built.volume->revision()}, 0)
                || !traffic.observe(1, {Vec3{-3, -1, -3} * scale, Vec3{3, 1, 3} * scale}, 30))
                throw std::runtime_error("traffic");
            QueryOptions query;
            query.policies.generic = traffic.capture();
            query.hierarchy.enabled = false;
            query.search.allowPartial = false;
            query.traversal.agentRadius = .2F * scale;
            for (const auto algorithm : {SearchAlgorithm::aStar,
                                         SearchAlgorithm::thetaStar,
                                         SearchAlgorithm::lazyThetaStar}) {
                query.search.algorithm = algorithm;
                for (const bool reverse : {false, true}) {
                    const Vec3 start{reverse ? 8.F * scale : -8.F * scale, 0, 0};
                    const Vec3 goal{-start.x, 0, 0};
                    const auto result =
                        NavigationPlanner::findPath(*built.volume, start, goal, query);
                    std::cout << "scale=" << scale << " algorithm=" << static_cast<int>(algorithm)
                              << " reverse=" << reverse << " cost=" << result.path.cost << '\n';
                    if (!result || result.path.cost >= 30 * scale
                        || !NavigationPathPostProcessor::validate(
                            result.path, *built.volume, query))
                        throw std::runtime_error(
                            "visible expensive edge must not erase the cheaper detour");
                }
            }
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
