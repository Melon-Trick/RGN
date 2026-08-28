#pragma once

#include <BeyondTheStars/Navigation/Foundation/NavigationAction.h>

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

inline constexpr NavCapabilityMask allNavCapabilities = (1U << 11U) - 1U;

[[nodiscard]] constexpr NavCapabilityMask capabilityBit(
    NavCapability capability) noexcept {
    return static_cast<NavCapabilityMask>(capability);
}

[[nodiscard]] constexpr bool hasCapabilities(
    NavCapabilityMask available, NavCapabilityMask required) noexcept {
    return (available & required) == required;
}

[[nodiscard]] NavCapabilityMask capabilityForAction(
    NavAction action) noexcept;

} // namespace beyond_the_stars
