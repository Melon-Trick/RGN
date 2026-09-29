#pragma once

#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/planning/core/navigation_path.h>

#include <optional>
#include <vector>

namespace beyond_the_stars {
namespace trajectory_detail {
inline constexpr float trajectoryEpsilon = 1.0e-6F;

struct CurveSegment {
    Vec3 start{};
    Vec3 end{};
    Vec3 startTangent{};
    Vec3 endTangent{};
    bool linear{};
};

struct ArcSample {
    Vec3 position{};
    float parameter{};
    float distance{};
    std::size_t segment{};
};

inline Vec3 evaluate(const CurveSegment& segment, float t) noexcept {
    if (segment.linear)
        return lerp(segment.start, segment.end, t);
    const float t2 = t * t;
    const float t3 = t2 * t;
    const float h10 = t3 - 2.0F * t2 + t;
    const float h01 = -2.0F * t3 + 3.0F * t2;
    const float h11 = t3 - t2;
    // Local displacement avoids cancellation of large world coordinates and preserves constant
    // axes exactly. In exact arithmetic this is the same Hermite polynomial (h00 + h01 = 1).
    return segment.start + (segment.end - segment.start) * h01 + segment.startTangent * h10
           + segment.endTangent * h11;
}

inline Vec3 derivative(const CurveSegment& segment, float t) noexcept {
    if (segment.linear)
        return segment.end - segment.start;
    const float t2 = t * t;
    return (segment.end - segment.start) * (6.0F * t - 6.0F * t2)
           + segment.startTangent * (3.0F * t2 - 4.0F * t + 1.0F)
           + segment.endTangent * (3.0F * t2 - 2.0F * t);
}

inline Vec3 secondDerivative(const CurveSegment& segment, float t) noexcept {
    if (segment.linear)
        return {};
    return (segment.end - segment.start) * (6.0F - 12.0F * t)
           + segment.startTangent * (6.0F * t - 4.0F) + segment.endTangent * (6.0F * t - 2.0F);
}

} // namespace trajectory_detail
struct NavigationTrajectory::Implementation {
    explicit Implementation(std::shared_ptr<RetainedMemoryBudget> budget,
                            std::optional<RetainedMemoryBudget::Reservation> lease)
        : memoryBudget(std::move(budget)), storageLease(std::move(lease)),
          segments(foundation_detail::SharedBudgetAllocator<trajectory_detail::CurveSegment>{
              memoryBudget.get()}),
          samples(foundation_detail::SharedBudgetAllocator<trajectory_detail::ArcSample>{
              memoryBudget.get()}) {}
    std::shared_ptr<RetainedMemoryBudget> memoryBudget;
    std::optional<RetainedMemoryBudget::Reservation> storageLease;
    NavigationTrajectorySettings settings;
    SmoothingSettings smoothing;
    Path source;
    foundation_detail::SharedBudgetVector<trajectory_detail::CurveSegment> segments;
    foundation_detail::SharedBudgetVector<trajectory_detail::ArcSample> samples;
    float length{};
    TrajectoryConstraintStamp stamp;
};

} // namespace beyond_the_stars
