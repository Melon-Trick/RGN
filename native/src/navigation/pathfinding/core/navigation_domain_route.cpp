#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_domain_route.h>

#include <algorithm>
#include <cmath>

namespace beyond_the_stars {

bool NavigationTransitionConstraint::valid() const noexcept {
    if (!entryDirection.finite() || !exitDirection.finite()
        || !std::isfinite(directionToleranceRadians) || directionToleranceRadians < 0.0F
        || directionToleranceRadians > math::pi || !std::isfinite(minimumSpeed)
        || minimumSpeed < 0.0F || !std::isfinite(maximumSpeed) || maximumSpeed < minimumSpeed
        || !std::isfinite(duration) || duration < 0.0F || !gravity.finite()
        || !std::ranges::all_of(guidePoints, [](Vec3 point) { return point.finite(); }))
        return false;
    if (motion == NavigationTransitionMotion::ballistic)
        return duration > 0.0F && maximumSpeed > 0.0F && entryDirection.lengthSquared() > 0.5F;
    if (motion == NavigationTransitionMotion::guided)
        return maximumSpeed > 0.0F && guidePoints.size() >= 2;
    return motion == NavigationTransitionMotion::unconstrained;
}

} // namespace beyond_the_stars
