#pragma once

#include <BeyondTheStars/Navigation/Runtime/AgentProfile.h>
#include <BeyondTheStars/Navigation/Providers/MultiDomainPlanner.h>

namespace beyond_the_stars {

struct UnifiedNavigationQuery {
    Vec3 start{};
    Vec3 goal{};
    NavigationAgentProfile agent{};
    QueryOptions pathfinding{};
    MultiDomainSettings routing{};
};

class UnifiedNavigationSystem final {
public:
    [[nodiscard]] std::optional<NavProviderId> registerProvider(
        std::shared_ptr<const INavigationProvider> provider);
    bool unregisterProvider(NavProviderId id);
    [[nodiscard]] std::shared_ptr<const INavigationProvider> provider(
        NavProviderId id) const;
    [[nodiscard]] std::vector<NavProviderId> providerIds() const;

    [[nodiscard]] std::optional<NavTransitionId> addTransition(
        NavDomainTransition transition);
    bool updateTransition(NavDomainTransition transition);
    bool removeTransition(NavTransitionId id);
    [[nodiscard]] std::vector<NavDomainTransition> transitions() const;
    void clear();

    [[nodiscard]] MultiDomainPathResult findPath(
        const UnifiedNavigationQuery& query) const;

private:
    MultiDomainPlanner planner_;
};

} // namespace beyond_the_stars
