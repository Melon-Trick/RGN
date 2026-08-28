#pragma once

#include <BeyondTheStars/Navigation/Foundation/NavigationCapabilities.h>
#include <BeyondTheStars/Navigation/Foundation/NavigationDomain.h>

#include <cstdint>

namespace beyond_the_stars {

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
