#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/runtime/agent_route_planner.h>
#include <beyond_the_stars/navigation/runtime/agent_routing/agent_route_policy_compiler.h>

#include <utility>

namespace beyond_the_stars {

AgentRoutePlanner::AgentRoutePlanner(const MultiDomainPlanner& planner) noexcept
    : planner_(planner) {}

MultiDomainPathResult AgentRoutePlanner::findPath(const AgentRouteQuery& query) const {
    MultiDomainPathResult result;
    auto compilation = runtime_detail::AgentRoutePolicyCompiler::compile(query);
    if (!compilation.policy) {
        result.query = {PathStatus::invalidRequest, {}, std::move(compilation.error)};
        return result;
    }
    return planner_.findPath(
        query.start, query.goal, compilation.policy->pathfinding, compilation.policy->routing);
}

} // namespace beyond_the_stars
