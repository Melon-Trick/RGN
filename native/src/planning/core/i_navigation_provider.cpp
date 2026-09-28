#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_graph.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <memory>
#include <utility>

namespace beyond_the_stars {

NavigationProviderGraphCapture
INavigationProvider::captureRoutingGraph(const QueryOptions&,
                                         const NavigationIncrementalSettings&) const {
    return {PathStatus::invalidRequest, {}, "provider does not expose a fine routing graph"};
}

NavigationInspection INavigationProvider::inspect(const InspectionSettings& settings) const {
    NavigationInspection result;
    result.domain = domain();
    result.revision = revision();
    result.status =
        settings.valid() ? InspectionStatus::unavailable : InspectionStatus::invalidRequest;
    return result;
}

std::shared_ptr<const TrajectoryConstraint>
INavigationProvider::captureMotionConstraint(const Path&) const {
    return {};
}

PathEstimate
INavigationProvider::estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    PathResult result = findPath(start, goal, options);
    const float cost = result.path.cost;
    const Vec3 endpoint = result.path.points.empty() ? start : result.path.points.back().position;
    return {result.status, cost, endpoint, std::move(result.path), std::move(result.message)};
}

} // namespace beyond_the_stars
