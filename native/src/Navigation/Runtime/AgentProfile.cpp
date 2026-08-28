#include <BeyondTheStars/Navigation/Runtime/AgentProfile.h>

#include <cmath>
#include <initializer_list>

namespace beyond_the_stars {

NavCapabilityMask capabilityForAction(NavAction action) noexcept {
    switch (action) {
    case NavAction::none: return 0;
    case NavAction::openDoor: return capabilityBit(NavCapability::openDoors);
    case NavAction::climb: return capabilityBit(NavCapability::climb);
    case NavAction::swim: return capabilityBit(NavCapability::swim);
    case NavAction::enterVent: return capabilityBit(NavCapability::useVents);
    case NavAction::takeCover: return capabilityBit(NavCapability::takeCover);
    case NavAction::jump: return capabilityBit(NavCapability::jump);
    case NavAction::land: return capabilityBit(NavCapability::fly);
    case NavAction::changeGravity:
        return capabilityBit(NavCapability::changeGravity);
    case NavAction::teleport: return capabilityBit(NavCapability::teleport);
    case NavAction::count: return allNavCapabilities + 1U;
    }
    return allNavCapabilities + 1U;
}

bool NavigationAgentProfile::valid() const noexcept {
    return capabilities != 0 && (capabilities & ~allNavCapabilities) == 0 &&
           std::isfinite(radius) && radius >= 0.0F &&
           std::isfinite(height) && height > 0.0F &&
           std::isfinite(maximumSpeed) && maximumSpeed > 0.0F &&
           std::isfinite(maximumAcceleration) && maximumAcceleration > 0.0F &&
           std::isfinite(maximumDeceleration) && maximumDeceleration > 0.0F &&
           std::isfinite(maximumJerk) && maximumJerk > 0.0F &&
           std::isfinite(maximumTurnRateRadians) &&
           maximumTurnRateRadians >= 0.0F;
}

bool NavigationAgentProfile::supports(NavCapability capability) const noexcept {
    return hasCapabilities(capabilities, capabilityBit(capability));
}

bool NavigationAgentProfile::supports(NavAction action) const noexcept {
    const NavCapabilityMask required = capabilityForAction(action);
    return (required & ~allNavCapabilities) == 0 &&
           hasCapabilities(capabilities, required);
}

bool NavigationAgentProfile::supports(NavDomain domain) const noexcept {
    switch (domain) {
    case NavDomain::ground: return supports(NavCapability::walk);
    case NavDomain::volume:
        return supports(NavCapability::fly) || supports(NavCapability::swim);
    case NavDomain::surface: return supports(NavCapability::traverseSurface);
    case NavDomain::custom: return true;
    case NavDomain::count: return false;
    }
    return false;
}

NavDomainMask NavigationAgentProfile::domainMask() const noexcept {
    NavDomainMask result = domainBit(NavDomain::custom);
    for (const NavDomain domain :
         {NavDomain::ground, NavDomain::volume, NavDomain::surface})
        if (supports(domain)) result |= domainBit(domain);
    return result;
}

} // namespace beyond_the_stars
