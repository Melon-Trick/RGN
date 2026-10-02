#include <rgn/engine/routing/agent_route_planner.h>
#include <rgn/engine/routing/agent_route_policy_compiler.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>

#include <utility>

namespace rgn {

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

} // namespace rgn
