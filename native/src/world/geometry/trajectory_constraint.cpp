#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>
#include <rgn/world/geometry/volume_segment_query.h>
#include <rgn/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>

namespace rgn {

namespace {
// A swept sphere is contained by this box. Proving every overlapping voxel empty
// certifies the whole segment without tiny clearance-based advances beside a wall.
// For occupied voxels, a padded slab broad phase may still certify separation.
// An overlap is inconclusive: the exact swept-sphere oracle follows.
std::optional<bool>
sweptBoundsCertificate(const Volume& volume, Vec3 start, Vec3 end, float radius) {
    const std::array<double, 3> low{
        static_cast<double>(std::min(start.x, end.x)) - static_cast<double>(radius),
        static_cast<double>(std::min(start.y, end.y)) - static_cast<double>(radius),
        static_cast<double>(std::min(start.z, end.z)) - static_cast<double>(radius)};
    const std::array<double, 3> high{
        static_cast<double>(std::max(start.x, end.x)) + static_cast<double>(radius),
        static_cast<double>(std::max(start.y, end.y)) + static_cast<double>(radius),
        static_cast<double>(std::max(start.z, end.z)) + static_cast<double>(radius)};
    const auto& bounds = volume.navigationBounds();
    const double scale = std::max({std::abs(low[0]),
                                   std::abs(low[1]),
                                   std::abs(low[2]),
                                   std::abs(high[0]),
                                   std::abs(high[1]),
                                   std::abs(high[2]),
                                   std::abs(static_cast<double>(bounds.min.x)),
                                   std::abs(static_cast<double>(bounds.min.y)),
                                   std::abs(static_cast<double>(bounds.min.z)),
                                   std::abs(static_cast<double>(bounds.max.x)),
                                   std::abs(static_cast<double>(bounds.max.y)),
                                   std::abs(static_cast<double>(bounds.max.z)),
                                   static_cast<double>(volume.voxelSize())});
    if (static_cast<double>(volume.voxelSize())
            <= 4 * static_cast<double>(std::numeric_limits<float>::epsilon()) * scale
        || low[0] <= static_cast<double>(bounds.min.x)
        || low[1] <= static_cast<double>(bounds.min.y)
        || low[2] <= static_cast<double>(bounds.min.z)
        || high[0] >= static_cast<double>(bounds.max.x)
        || high[1] >= static_cast<double>(bounds.max.y)
        || high[2] >= static_cast<double>(bounds.max.z))
        return std::nullopt;
    const auto first = volume.worldToVoxel(
        {static_cast<float>(low[0]), static_cast<float>(low[1]), static_cast<float>(low[2])});
    const auto last = volume.worldToVoxel(
        {static_cast<float>(high[0]), static_cast<float>(high[1]), static_cast<float>(high[2])});
    if (!first || !last)
        return std::nullopt;
    const auto dimensions = volume.dimensions();
    const Int3 minimum{
        std::max(0, first->x - 1), std::max(0, first->y - 1), std::max(0, first->z - 1)};
    const Int3 maximum{std::min(dimensions.x - 1, last->x + 1),
                       std::min(dimensions.y - 1, last->y + 1),
                       std::min(dimensions.z - 1, last->z + 1)};
    std::size_t count = 1;
    constexpr auto budget = configuration::defaults::volume::query::maximumVisitedVoxels;
    for (const auto width :
         {maximum.x - minimum.x + 1, maximum.y - minimum.y + 1, maximum.z - minimum.z + 1}) {
        if (static_cast<std::size_t>(width) > budget / count)
            return std::nullopt;
        count *= static_cast<std::size_t>(width);
    }
    bool inconclusive = false;
    for (auto z = minimum.z; z <= maximum.z; ++z)
        for (auto y = minimum.y; y <= maximum.y; ++y)
            for (auto x = minimum.x; x <= maximum.x; ++x) {
                const Int3 coordinate{x, y, z};
                const auto voxel = volume.voxelBounds(coordinate);
                if (static_cast<double>(voxel.max.x) < low[0]
                    || static_cast<double>(voxel.max.y) < low[1]
                    || static_cast<double>(voxel.max.z) < low[2]
                    || static_cast<double>(voxel.min.x) > high[0]
                    || static_cast<double>(voxel.min.y) > high[1]
                    || static_cast<double>(voxel.min.z) > high[2])
                    continue;
                if (volume.occupied(coordinate)) {
                    const auto direction = end - start;
                    // An actual colliding point is enough to reject the candidate.
                    // The projection is only a witness proposal, never a clearance certificate.
                    if (direction.lengthSquared() > 0) {
                        const float t =
                            std::clamp(dot((voxel.min + voxel.max) * .5F - start, direction)
                                           / direction.lengthSquared(),
                                       0.F,
                                       1.F);
                        const auto witness = lerp(start, end, t);
                        if (volume.clearanceAt(witness, radius + volume.voxelSize()) <= radius)
                            return false;
                    }
                    // The existing slab primitive treats tiny components as parallel.
                    // Do not use its negative result as a certificate in that case.
                    for (const float component : {direction.x, direction.y, direction.z})
                        if (component != 0 && std::abs(component) < 1.e-8F)
                            return std::nullopt;
                    const float padding =
                        radius
                        + static_cast<float>(
                            8 * static_cast<double>(std::numeric_limits<float>::epsilon()) * scale);
                    const Vec3 inset{padding, padding, padding};
                    const Aabb expanded{voxel.min - inset, voxel.max + inset};
                    if (!expanded.min.finite() || !expanded.max.finite()
                        || intersectSegmentAabb(start, end, expanded).hit)
                        inconclusive = true;
                }
            }
    return inconclusive ? std::nullopt : std::optional<bool>{true};
}
} // namespace

float TrajectoryConstraint::preferredRoom(Vec3 point, float radius, float horizon) const {
    if (!point.finite() || !std::isfinite(radius) || radius < 0 || !std::isfinite(horizon)
        || horizon <= 0)
        return 0;
    float low = 0, high = horizon;
    for (int i = 0; i < 5; ++i) {
        const float middle = (low + high) * .5F;
        if (permitsSegment(point, point, radius + middle))
            low = middle;
        else
            high = middle;
    }
    return low;
}

float VolumeTrajectoryConstraint::preferredRoom(Vec3 point, float radius, float horizon) const {
    const auto* selected = volume();
    if (!selected || !point.finite() || !std::isfinite(radius) || radius < 0
        || !std::isfinite(horizon) || horizon <= 0 || !std::isfinite(radius + horizon))
        return 0;
    return std::clamp(selected->clearanceAt(point, radius + horizon) - radius, 0.F, horizon);
}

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
    return classifySegment(start, end, radius) == TrajectorySegmentStatus::permitted;
}
TrajectorySegmentStatus
VolumeTrajectoryConstraint::classifySegment(Vec3 start, Vec3 end, float radius) const {
    return world_detail::classifyVolumeSegment(
        volume(),
        start,
        end,
        radius,
        static_cast<std::size_t>(configuration::defaults::volume::query::maximumVisitedVoxels));
}
TrajectorySegmentStatus classifyTrajectorySegment(const TrajectoryConstraint& constraint,
                                                  Vec3 start,
                                                  Vec3 end,
                                                  float radius) {
    if (!validTrajectorySegmentInput(start, end, radius))
        return TrajectorySegmentStatus::invalidRequest;
    if (const auto* detailed = dynamic_cast<const ClassifiedTrajectoryQueries*>(&constraint)) {
        const auto status = detailed->classifySegment(start, end, radius);
        if (!validTrajectorySegmentStatus(status))
            throw std::logic_error("invalid classified trajectory result");
        return status;
    }
    return constraint.permitsSegment(start, end, radius)
               ? TrajectorySegmentStatus::permitted
               : TrajectorySegmentStatus::unclassifiedRefusal;
}
TrajectorySegmentStatus world_detail::classifyVolumeSegment(
    const Volume* volume_, Vec3 start, Vec3 end, float radius, std::size_t maximumChecks) {
    if (!volume_ || !validTrajectorySegmentInput(start, end, radius))
        return TrajectorySegmentStatus::invalidRequest;
    if (!volume_->contains(start) || !volume_->contains(end))
        return TrajectorySegmentStatus::rejected;
    // Distance to occupied voxel boxes AND the world boundary is 1-Lipschitz. Advancing by
    // less than clearance-radius certifies the whole swept sphere, not just voxel centers.
    // The half margin is conservative under rounding; work is bounded by the spatial-query
    // budget. Exhaustion rejects this candidate and preserves the discrete route.
    const float horizon = radius + volume_->voxelSize();
    if (!std::isfinite(horizon) || horizon <= radius)
        return TrajectorySegmentStatus::unclassifiedRefusal;
    const float length = distance(start, end);
    double fraction = 0;
    Vec3 current = start;
    bool checkedBounds = false;
    for (std::size_t check = 0; check < maximumChecks; ++check) {
        const float clearance = volume_->clearanceAt(current, horizon);
        const float margin = clearance - radius;
        if (!(margin > 0.0F))
            return TrajectorySegmentStatus::rejected;
        const float remaining = distance(current, end);
        const float advance = margin * 0.5F;
        if (remaining <= advance)
            return TrajectorySegmentStatus::permitted;
        // Easy short chords finish using only the clearance queries above. Invoke
        // the bounded broad phase when repeated advancement starts doing extra work.
        if (!checkedBounds && check >= 4) {
            if (!(volume_->clearanceAt(end, horizon) > radius))
                return TrajectorySegmentStatus::rejected;
            if (const auto certificate = sweptBoundsCertificate(*volume_, start, end, radius))
                return *certificate ? TrajectorySegmentStatus::permitted
                                    : TrajectorySegmentStatus::rejected;
            checkedBounds = true;
        }
        // Always evaluate the original segment. Repeated interpolation from current
        // accumulates transverse rounding drift during near-tangent advances.
        fraction += static_cast<double>(advance) / static_cast<double>(length);
        const Vec3 next = lerp(start, end, static_cast<float>(std::min(fraction, 1.0)));
        if (next == current)
            return TrajectorySegmentStatus::unclassifiedRefusal;
        current = next;
    }
    return TrajectorySegmentStatus::budgetExceeded;
}

} // namespace rgn
