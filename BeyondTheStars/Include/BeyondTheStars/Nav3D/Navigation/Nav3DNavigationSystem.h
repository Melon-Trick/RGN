#pragma once

#include <BeyondTheStars/Nav3D/Navigation/Nav3DNavigationTypes.h>
#include <BeyondTheStars/Nav3D/Providers/Nav3DMultiDomainPlanner.h>

namespace beyond_the_stars {

struct UnifiedNavigationQuery {
    Vec3 start{};
    Vec3 goal{};
    NavigationAgentProfile agent{};
    QueryOptions pathfinding{};
    Nav3DMultiDomainSettings routing{};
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

    [[nodiscard]] Nav3DMultiDomainPathResult findPath(
        const UnifiedNavigationQuery& query) const;

private:
    Nav3DMultiDomainPlanner planner_;
};

} // namespace beyond_the_stars
