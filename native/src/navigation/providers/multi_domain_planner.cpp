#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_path_assembler.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_route_search.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_store.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars {

bool NavigationTransitionConstraint::valid() const noexcept {
    if (!entryDirection.finite() || !exitDirection.finite()
        || !std::isfinite(directionToleranceRadians) || directionToleranceRadians < 0.0F
        || directionToleranceRadians > math::pi || !std::isfinite(minimumSpeed)
        || minimumSpeed < 0.0F || !std::isfinite(maximumSpeed) || maximumSpeed < minimumSpeed
        || !std::isfinite(duration) || duration < 0.0F || !gravity.finite())
        return false;
    if (motion == NavigationTransitionMotion::ballistic)
        return duration > 0.0F && maximumSpeed > 0.0F && entryDirection.lengthSquared() > 0.5F;
    if (motion == NavigationTransitionMotion::guided)
        return maximumSpeed > 0.0F && guidePoints.size() >= 2
               && std::ranges::all_of(guidePoints, [](Vec3 point) { return point.finite(); });
    return true;
}

bool NavDomainTransition::valid() const noexcept {
    return fromProvider != 0 && toProvider != 0 && entry.finite() && exit.finite()
           && std::isfinite(traversalCost) && traversalCost >= 0.0F && constraint.valid();
}

struct MultiDomainPlanner::Implementation {
    multi_domain_detail::MultiDomainStore store;
};

MultiDomainPlanner::MultiDomainPlanner() : implementation_(std::make_unique<Implementation>()) {}

MultiDomainPlanner::~MultiDomainPlanner() = default;
MultiDomainPlanner::MultiDomainPlanner(MultiDomainPlanner&&) noexcept = default;
MultiDomainPlanner& MultiDomainPlanner::operator=(MultiDomainPlanner&&) noexcept = default;

std::optional<NavProviderId>
MultiDomainPlanner::registerProvider(std::shared_ptr<const INavigationProvider> provider) {
    return implementation_ ? implementation_->store.registerProvider(std::move(provider))
                           : std::nullopt;
}

bool MultiDomainPlanner::unregisterProvider(NavProviderId id) {
    return implementation_ && implementation_->store.unregisterProvider(id);
}

std::shared_ptr<const INavigationProvider> MultiDomainPlanner::provider(NavProviderId id) const {
    return implementation_ ? implementation_->store.provider(id) : nullptr;
}

std::vector<NavProviderId> MultiDomainPlanner::providerIds() const {
    return implementation_ ? implementation_->store.providerIds() : std::vector<NavProviderId>{};
}

std::optional<NavTransitionId> MultiDomainPlanner::addTransition(NavDomainTransition transition) {
    return implementation_ ? implementation_->store.addTransition(std::move(transition))
                           : std::nullopt;
}

bool MultiDomainPlanner::updateTransition(NavDomainTransition transition) {
    return implementation_ && implementation_->store.updateTransition(std::move(transition));
}

bool MultiDomainPlanner::removeTransition(NavTransitionId id) {
    return implementation_ && implementation_->store.removeTransition(id);
}

std::vector<NavDomainTransition> MultiDomainPlanner::transitions() const {
    return implementation_ ? implementation_->store.transitions()
                           : std::vector<NavDomainTransition>{};
}

void MultiDomainPlanner::clear() {
    if (implementation_)
        implementation_->store.clear();
}

MultiDomainPathResult MultiDomainPlanner::findPath(Vec3 start,
                                                   Vec3 goal,
                                                   const QueryOptions& queryOptions,
                                                   const MultiDomainSettings& settings) const {
    if (!implementation_) {
        MultiDomainPathResult result;
        result.query = {
            PathStatus::invalidRequest, {}, "multi-domain planner has no implementation"};
        return result;
    }
    const auto graph = implementation_->store.snapshot();
    return multi_domain_detail::MultiDomainPathAssembler::assemble(
        *graph,
        multi_domain_detail::MultiDomainRouteSearch::find(
            *graph, start, goal, queryOptions, settings));
}

} // namespace beyond_the_stars
