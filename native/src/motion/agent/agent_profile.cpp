#include <rgn/motion/agent/agent_profile.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>

#include <cmath>

namespace rgn {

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

} // namespace rgn
