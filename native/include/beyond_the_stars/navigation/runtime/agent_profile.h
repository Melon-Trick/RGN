#pragma once

#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>

namespace beyond_the_stars {

/// Traversal capabilities, dimensions and kinematic limits of one agent class/instance.
///
/// Domain/action sets are host-extensible. Empty actions reject every special transition; the
/// default ground domain accepts only built-in ground providers until the host opts into others.
struct NavigationAgentProfile {
    /// Navigation data domains the agent may enter.
    NavigationDomainSet domains{navigation_domains::ground};
    /// Executable transition actions the agent may use.
    NavigationActionSet actions;
    /// Hard spherical/horizontal clearance radius and representative height.
    float radius{};
    float height{1.8F};
    /// Linear speed, acceleration, braking and jerk limits in host units per second powers.
    float maximumSpeed{2.0F};
    float maximumAcceleration{8.0F};
    float maximumDeceleration{12.0F};
    float maximumJerk{64.0F};
    /// Maximum facing-direction change per second in radians.
    float maximumTurnRateRadians{math::pi};
    /// Forbids lateral/reverse desired velocity when true.
    bool moveOnlyInFacingDirection{};

    /// Validates finite non-negative dimensions and motion limits.
    [[nodiscard]] bool valid() const noexcept;
    /// Returns whether @p action is valid and allowed by actions.
    [[nodiscard]] bool supports(NavAction action) const noexcept;
    /// Returns whether @p domain is valid and allowed by domains.
    [[nodiscard]] bool supports(NavDomain domain) const noexcept;
};

} // namespace beyond_the_stars
