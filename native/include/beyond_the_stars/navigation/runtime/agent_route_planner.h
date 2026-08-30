#pragma once

#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/runtime/agent_profile.h>

namespace beyond_the_stars {

/// Multi-domain route request combined with one agent capability profile.
struct AgentRouteQuery {
    /// World-space endpoints.
    Vec3 start{};
    Vec3 goal{};
    /// Domain/action and physical limits.
    NavigationAgentProfile agent{};
    /// Fine provider path options.
    QueryOptions pathfinding{};
    /// Coarse multi-domain topology budgets/policy.
    MultiDomainSettings routing{};
};

/// Non-owning agent-aware facade over a configured MultiDomainPlanner.
class AgentRoutePlanner final {
public:
    /// Binds to @p planner, which must outlive this facade and all calls.
    explicit AgentRoutePlanner(const MultiDomainPlanner& planner) noexcept;
    /// Prevents binding to a temporary planner.
    AgentRoutePlanner(MultiDomainPlanner&&) = delete;

    /// Plans across only domains/actions allowed by query.agent.
    [[nodiscard]] MultiDomainPathResult findPath(const AgentRouteQuery& query) const;

private:
    const MultiDomainPlanner& planner_;
};

} // namespace beyond_the_stars
