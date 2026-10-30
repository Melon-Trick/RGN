#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_domain_transition.h>

#include <cmath>

namespace rgn {

bool NavDomainTransition::valid() const noexcept {
    return fromProvider != 0 && toProvider != 0 && entry.finite() && exit.finite()
           && std::isfinite(traversalCost) && traversalCost >= 0.0F && constraint.valid()
           && (!portal
               || (portal->valid() && !action.valid() && traversalCost == 0.0F
                   && constraint.motion == NavigationTransitionMotion::unconstrained));
}

} // namespace rgn
