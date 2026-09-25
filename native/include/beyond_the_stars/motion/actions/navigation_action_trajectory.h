#pragma once
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_link_physics.h>

#include <functional>
#include <memory>
#include <optional>

namespace beyond_the_stars {
/// Immutable time curve, independent of action lifecycle callbacks and live bodies.
/// Sampling must be pure and thread-safe. Hosts may implement other continuous actions.
/// Geometry alone is not a collision, landing, actuator or reservation certificate.
class NavigationActionTrajectory {
public:
    NavigationActionTrajectory() = default;
    NavigationActionTrajectory(const NavigationActionTrajectory&) = default;
    NavigationActionTrajectory& operator=(const NavigationActionTrajectory&) = default;
    NavigationActionTrajectory(NavigationActionTrajectory&&) = default;
    NavigationActionTrajectory& operator=(NavigationActionTrajectory&&) = default;
    virtual ~NavigationActionTrajectory() = default;
    [[nodiscard]] virtual float duration() const noexcept = 0;
    /// Seconds must be within [0,duration]. Endpoint velocity is the pre-contact velocity,
    /// never an implicit stop/landing impulse. Unsupported/non-finite states return no value.
    [[nodiscard]] virtual std::optional<MovementState> sample(float seconds) const = 0;
};
struct NavigationActionStep {
    MovementState state;
    float elapsedSeconds{};
};
/// Advance a pure local playback clock by one tick, clamping only at the action endpoint.
/// No mutation on failure, no implicit contact or acknowledgement. Invalid host states fail.
[[nodiscard]] std::optional<NavigationActionStep> advanceActionTrajectory(
    const NavigationActionTrajectory& trajectory, float elapsedSeconds, float deltaTime);
/// Prepare a ballistic/guided envelope once; null means an unsupported or infeasible envelope.
/// Bounds guide storage before copying. Does not call a live action or assume a gravity axis.
[[nodiscard]] std::shared_ptr<const NavigationActionTrajectory>
makeActionTrajectory(Vec3 from,
                     Vec3 to,
                     const NavigationTransitionConstraint& constraint,
                     std::size_t maximumGuidePoints);
[[nodiscard]] std::shared_ptr<const NavigationActionTrajectory>
makeActionTrajectory(Vec3 from,
                     Vec3 to,
                     std::size_t maximumGuidePoints,
                     const std::function<void(NavigationLinkPhysics&)>& configure);
} // namespace beyond_the_stars
