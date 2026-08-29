#pragma once

#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/runtime/agent_profile.h>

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
