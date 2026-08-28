#include <BeyondTheStars/Navigation/Runtime/UnifiedNavigationSystem.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace beyond_the_stars {

std::optional<NavProviderId> UnifiedNavigationSystem::registerProvider(
    std::shared_ptr<const INavigationProvider> providerValue) {
    return planner_.registerProvider(std::move(providerValue));
}

bool UnifiedNavigationSystem::unregisterProvider(NavProviderId id) {
    return planner_.unregisterProvider(id);
}

std::shared_ptr<const INavigationProvider> UnifiedNavigationSystem::provider(
    NavProviderId id) const {
    return planner_.provider(id);
}

std::vector<NavProviderId> UnifiedNavigationSystem::providerIds() const {
    return planner_.providerIds();
}

std::optional<NavTransitionId> UnifiedNavigationSystem::addTransition(
    NavDomainTransition transition) {
    return planner_.addTransition(std::move(transition));
}

bool UnifiedNavigationSystem::updateTransition(NavDomainTransition transition) {
    return planner_.updateTransition(std::move(transition));
}

bool UnifiedNavigationSystem::removeTransition(NavTransitionId id) {
    return planner_.removeTransition(id);
}

std::vector<NavDomainTransition> UnifiedNavigationSystem::transitions() const {
    return planner_.transitions();
}

void UnifiedNavigationSystem::clear() {
    planner_.clear();
}

MultiDomainPathResult UnifiedNavigationSystem::findPath(
    const UnifiedNavigationQuery& query) const {
    MultiDomainPathResult result;
    if (!query.agent.valid() || !query.start.finite() || !query.goal.finite() ||
        !std::isfinite(query.pathfinding.traversal.agentRadius) ||
        query.pathfinding.traversal.agentRadius < 0.0F) {
        result.query = {PathStatus::invalidRequest, {},
                        "invalid agent navigation query"};
        return result;
    }

    QueryOptions pathfinding = query.pathfinding;
    pathfinding.traversal.agentRadius = std::max(
        pathfinding.traversal.agentRadius, query.agent.radius);
    MultiDomainSettings routing = query.routing;
    routing.allowedDomains.intersect(query.agent.domains);
    routing.actions.intersect(query.agent.actions);
    if (!routing.valid()) {
        result.query = {PathStatus::invalidRequest, {},
                        "agent cannot use any requested navigation domain"};
        return result;
    }
    return planner_.findPath(query.start, query.goal, pathfinding, routing);
}

} // namespace beyond_the_stars
