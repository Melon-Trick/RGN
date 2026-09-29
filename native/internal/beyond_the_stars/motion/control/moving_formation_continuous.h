#pragma once
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>

#include <optional>
#include <span>

namespace beyond_the_stars::moving_formation_detail {
/// Borrowed layout frames plus one native fitted centre curve. The parameter is common to all
/// members; local offsets are transformed by one rigid orthonormal frame at every sample.
class ContinuousGeometry {
public:
    using Targets = foundation_detail::SharedBudgetVector<Vec3>;
    ContinuousGeometry(std::span<const NavigationTransform> guide,
                       std::span<const Targets> targets,
                       NavigationTrajectory centre) noexcept;
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] float length() const noexcept;
    [[nodiscard]] std::optional<Vec3> position(std::size_t member, float phase) const noexcept;
    [[nodiscard]] std::optional<NavigationTransform> frame(float phase) const noexcept;

private:
    std::span<const NavigationTransform> guide_;
    std::span<const Targets> targets_;
    NavigationTrajectory centre_;
};
} // namespace beyond_the_stars::moving_formation_detail
