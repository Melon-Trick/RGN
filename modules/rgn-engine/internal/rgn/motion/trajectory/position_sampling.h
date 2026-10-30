#pragma once
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <optional>
namespace rgn::trajectory_detail {
/// Private synchronous value read. The trajectory stays immutable and alive.
/// Presence and position bits match the full sample, including invalid inputs,
/// tangent degeneracy, clamp/tie behavior and the retained fitting topology.
/// Validity is never inferred from position alone; the full frame guard is shared.
/// No curvature is returned and no controller, source or floating mode is mutated.
/// O(log A) location for A arc samples, O(1) geometry/auxiliary storage; no allocation,
/// callbacks or retained cache. Fitting/retargeting and ownership stay with the curve.
struct PositionSampling {
    [[nodiscard]] static std::optional<Vec3> sample(const NavigationTrajectory&, float) noexcept;
};
} // namespace rgn::trajectory_detail
