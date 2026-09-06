#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <cmath>
#include <cstddef>

namespace beyond_the_stars {

TrajectoryConstraintStamp VolumeTrajectoryConstraint::stamp() const {
    const auto* volume_ = volume();
    return volume_ ? TrajectoryConstraintStamp{navigation_domains::volume,
                                               volume_->id(),
                                               volume_->revision()}
                   : TrajectoryConstraintStamp{};
}

bool VolumeTrajectoryConstraint::contains(Vec3 point) const {
    return permitsSegment(point, point, 0.0F);
}

bool VolumeTrajectoryConstraint::permitsSegment(Vec3 start, Vec3 end, float radius) const {
    const auto* volume_ = volume();
    if (!volume_ || !start.finite() || !end.finite() || !std::isfinite(radius) || radius < 0.0F
        || !volume_->contains(start) || !volume_->contains(end))
        return false;
    // Distance to occupied voxel boxes AND the world boundary is 1-Lipschitz. Advancing by
    // less than clearance-radius certifies the whole swept sphere, not just voxel centers.
    // The half margin is conservative under rounding; work is bounded by the spatial-query
    // budget. Exhaustion rejects this candidate and preserves the discrete route.
    const float horizon = radius + volume_->voxelSize();
    if (!std::isfinite(horizon) || horizon <= radius)
        return false;
    Vec3 current = start;
    for (std::size_t check = 0; check < static_cast<std::size_t>(
                                    configuration::defaults::volume::query::maximumVisitedVoxels);
         ++check) {
        const float clearance = volume_->clearanceAt(current, horizon);
        const float margin = clearance - radius;
        if (!(margin > 0.0F))
            return false;
        const float remaining = distance(current, end);
        const float advance = margin * 0.5F;
        if (remaining <= advance)
            return true;
        const Vec3 next = lerp(current, end, advance / remaining);
        if (next == current)
            return false;
        current = next;
    }
    return false;
}

} // namespace beyond_the_stars
