#pragma once

#include <BeyondTheStars/Navigation/Providers/INavigationProvider.h>
#include <BeyondTheStars/Navigation/Semantic/NavigationSemantic.h>

#include <cstdint>

namespace beyond_the_stars {

enum class NavCapability : std::uint32_t {
    walk = 1U << 0U,
    fly = 1U << 1U,
    swim = 1U << 2U,
    traverseSurface = 1U << 3U,
    climb = 1U << 4U,
    jump = 1U << 5U,
    openDoors = 1U << 6U,
    useVents = 1U << 7U,
    takeCover = 1U << 8U,
    changeGravity = 1U << 9U,
    teleport = 1U << 10U,
};

using NavCapabilityMask = std::uint32_t;
using NavDomainMask = std::uint32_t;

inline constexpr NavCapabilityMask allNavCapabilities = (1U << 11U) - 1U;
inline constexpr NavDomainMask allNavDomains = (1U << 4U) - 1U;

[[nodiscard]] constexpr NavCapabilityMask capabilityBit(
    NavCapability capability) noexcept {
    return static_cast<NavCapabilityMask>(capability);
}

[[nodiscard]] constexpr NavDomainMask domainBit(NavDomain domain) noexcept {
    return NavDomainMask{1} << static_cast<std::uint32_t>(domain);
}

[[nodiscard]] constexpr bool hasCapabilities(
    NavCapabilityMask available, NavCapabilityMask required) noexcept {
    return (available & required) == required;
}

[[nodiscard]] NavCapabilityMask capabilityForAction(
    NavAction action) noexcept;

struct NavigationAgentProfile {
    NavCapabilityMask capabilities{capabilityBit(NavCapability::walk)};
    float radius{};
    float height{1.8F};
    float maximumSpeed{2.0F};
    float maximumAcceleration{8.0F};
    float maximumDeceleration{12.0F};
    float maximumJerk{64.0F};
    float maximumTurnRateRadians{3.14159265358979323846F};
    bool moveOnlyInFacingDirection{};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool supports(NavCapability capability) const noexcept;
    [[nodiscard]] bool supports(NavAction action) const noexcept;
    [[nodiscard]] bool supports(NavDomain domain) const noexcept;
    [[nodiscard]] NavDomainMask domainMask() const noexcept;
};

} // namespace beyond_the_stars
