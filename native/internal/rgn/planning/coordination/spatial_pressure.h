#pragma once
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace rgn::planning_detail {
/// Query-local line-integral workspace. Region order and scalar additions stay
/// with the consumer; no ownership, callback, allocation or collision certificate.
/// The exact slab oracle remains the fallback. A separated projection contributes
/// zero only when the segment norm cannot overflow and a full component-span halo
/// also misses. The halo keeps rounded zero-width contacts on the exact fallback,
/// including their signed zeros. Malformed boxes and extreme coordinates fall back.
class SpatialPressureSegment {
public:
    SpatialPressureSegment(Vec3 from, Vec3 to) noexcept
        : from_(from), to_(to),
          envelope_{{std::min(from.x, to.x), std::min(from.y, to.y), std::min(from.z, to.z)},
                    {std::max(from.x, to.x), std::max(from.y, to.y), std::max(from.z, to.z)}},
          bounded_(bounded(from) && bounded(to)) {
        if (bounded_) {
            const auto delta = to - from;
            const Vec3 span{std::abs(delta.x), std::abs(delta.y), std::abs(delta.z)};
            envelope_.min = envelope_.min - span;
            envelope_.max = envelope_.max + span;
        }
    }

    [[nodiscard]] double lengthThrough(const Aabb& bounds) noexcept {
        if (bounded_ && bounds.min.x <= bounds.max.x && bounds.min.y <= bounds.max.y
            && bounds.min.z <= bounds.max.z
            && (envelope_.max.x < bounds.min.x || envelope_.min.x > bounds.max.x
                || envelope_.max.y < bounds.min.y || envelope_.min.y > bounds.max.y
                || envelope_.max.z < bounds.min.z || envelope_.min.z > bounds.max.z))
            return 0.;
        const auto interval = intersectSegmentAabb(from_, to_, bounds);
        if (!interval.hit)
            return 0.;
        if (!length_)
            length_ = distance(from_, to_);
        return static_cast<double>(*length_) * static_cast<double>(interval.exit - interval.entry);
    }

private:
    // Binary32 range certificate, not a geometric tolerance: coordinates <=2^62
    // yield deltas <=2^63, and three rounded squares/sums stay below FLT_MAX
    // (3*2^126 versus approximately 4*2^126), in every supported rounding mode.
    static_assert(std::numeric_limits<float>::is_iec559
                  && std::numeric_limits<float>::max_exponent == 128);
    static constexpr float finiteNormCoordinateLimit = 0x1p62F;
    static bool bounded(Vec3 point) noexcept {
        return std::abs(point.x) <= finiteNormCoordinateLimit
               && std::abs(point.y) <= finiteNormCoordinateLimit
               && std::abs(point.z) <= finiteNormCoordinateLimit;
    }
    Vec3 from_, to_;
    Aabb envelope_;
    bool bounded_;
    std::optional<float> length_;
};
} // namespace rgn::planning_detail
