#pragma once

#include <BeyondTheStars/Navigation/Providers/MultiDomainPlanner.h>
#include <BeyondTheStars/Navigation/Runtime/AgentProfile.h>

namespace beyond_the_stars {

struct AgentRouteQuery {
    Vec3 start{};
    Vec3 goal{};
    NavigationAgentProfile agent{};
    QueryOptions pathfinding{};
    MultiDomainSettings routing{};
};

class AgentRoutePlanner final {
public:
    explicit AgentRoutePlanner(const MultiDomainPlanner& planner) noexcept;
    AgentRoutePlanner(MultiDomainPlanner&&) = delete;

    [[nodiscard]] MultiDomainPathResult findPath(
        const AgentRouteQuery& query) const;

private:
    const MultiDomainPlanner& planner_;
};

} // namespace beyond_the_stars
