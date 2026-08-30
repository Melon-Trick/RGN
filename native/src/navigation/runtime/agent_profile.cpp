#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/runtime/agent_profile.h>

#include <cmath>

namespace beyond_the_stars {

bool NavigationAgentProfile::valid() const noexcept {
    return !domains.empty() && std::isfinite(radius) && radius >= 0.0F && std::isfinite(height)
           && height > 0.0F && std::isfinite(maximumSpeed) && maximumSpeed > 0.0F
           && std::isfinite(maximumAcceleration) && maximumAcceleration > 0.0F
           && std::isfinite(maximumDeceleration) && maximumDeceleration > 0.0F
           && std::isfinite(maximumJerk) && maximumJerk > 0.0F
           && std::isfinite(maximumTurnRateRadians) && maximumTurnRateRadians >= 0.0F;
}

bool NavigationAgentProfile::supports(NavAction action) const noexcept {
    return actions.allows(action);
}

bool NavigationAgentProfile::supports(NavDomain domain) const noexcept {
    return domains.allows(domain);
}

} // namespace beyond_the_stars
