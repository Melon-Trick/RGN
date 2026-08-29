#include <BeyondTheStars/Navigation/Providers/MultiDomainPlanner.h>

#include <BeyondTheStars/Navigation/Providers/MultiDomain/MultiDomainPathAssembler.h>
#include <BeyondTheStars/Navigation/Providers/MultiDomain/MultiDomainRouteSearch.h>
#include <BeyondTheStars/Navigation/Providers/MultiDomain/MultiDomainStore.h>

#include <cmath>
#include <utility>

namespace beyond_the_stars {

bool NavDomainTransition::valid() const noexcept {
    return fromProvider != 0 && toProvider != 0 && entry.finite() &&
           exit.finite() && std::isfinite(traversalCost) &&
           traversalCost >= 0.0F;
}

struct MultiDomainPlanner::Implementation {
    multi_domain_detail::MultiDomainStore store;
};

MultiDomainPlanner::MultiDomainPlanner()
    : implementation_(std::make_unique<Implementation>()) {}

MultiDomainPlanner::~MultiDomainPlanner() = default;
MultiDomainPlanner::MultiDomainPlanner(MultiDomainPlanner&&) noexcept = default;
MultiDomainPlanner& MultiDomainPlanner::operator=(
    MultiDomainPlanner&&) noexcept = default;

std::optional<NavProviderId> MultiDomainPlanner::registerProvider(
    std::shared_ptr<const INavigationProvider> provider) {
    return implementation_
               ? implementation_->store.registerProvider(std::move(provider))
               : std::nullopt;
}

bool MultiDomainPlanner::unregisterProvider(NavProviderId id) {
    return implementation_ && implementation_->store.unregisterProvider(id);
}

std::shared_ptr<const INavigationProvider> MultiDomainPlanner::provider(
    NavProviderId id) const {
    return implementation_ ? implementation_->store.provider(id) : nullptr;
}

std::vector<NavProviderId> MultiDomainPlanner::providerIds() const {
    return implementation_ ? implementation_->store.providerIds()
                           : std::vector<NavProviderId>{};
}

std::optional<NavTransitionId> MultiDomainPlanner::addTransition(
    NavDomainTransition transition) {
    return implementation_
               ? implementation_->store.addTransition(std::move(transition))
               : std::nullopt;
}

bool MultiDomainPlanner::updateTransition(NavDomainTransition transition) {
    return implementation_ &&
           implementation_->store.updateTransition(std::move(transition));
}

bool MultiDomainPlanner::removeTransition(NavTransitionId id) {
    return implementation_ && implementation_->store.removeTransition(id);
}

std::vector<NavDomainTransition> MultiDomainPlanner::transitions() const {
    return implementation_ ? implementation_->store.transitions()
                           : std::vector<NavDomainTransition>{};
}

void MultiDomainPlanner::clear() {
    if (implementation_) implementation_->store.clear();
}

MultiDomainPathResult MultiDomainPlanner::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& queryOptions,
    const MultiDomainSettings& settings) const {
    if (!implementation_) {
        MultiDomainPathResult result;
        result.query = {PathStatus::invalidRequest, {},
                        "multi-domain planner has no implementation"};
        return result;
    }
    const auto graph = implementation_->store.snapshot();
    return multi_domain_detail::MultiDomainPathAssembler::assemble(
        *graph, multi_domain_detail::MultiDomainRouteSearch::find(
                    *graph, start, goal, queryOptions, settings));
}

} // namespace beyond_the_stars
