#include <beyond_the_stars/navigation/runtime/agent_route_planner.h>
#include <beyond_the_stars/navigation/runtime/agent_routing/agent_route_policy_compiler.h>

#include <algorithm>
#include <utility>

namespace beyond_the_stars::runtime_detail {

AgentRoutePolicyCompilation AgentRoutePolicyCompiler::compile(const AgentRouteQuery& query) {
    if (!query.agent.valid() || !query.start.finite() || !query.goal.finite()
        || !query.pathfinding.valid() || !query.routing.valid())
        return {{}, "invalid agent route query"};

    CompiledAgentRoutePolicy compiled;
    compiled.pathfinding = query.pathfinding;
    compiled.pathfinding.traversal.agentRadius =
        std::max(compiled.pathfinding.traversal.agentRadius, query.agent.radius);
    compiled.routing = query.routing;
    compiled.routing.allowedDomains.intersect(query.agent.domains);
    compiled.routing.actions.intersect(query.agent.actions);
    if (!compiled.routing.valid())
        return {{}, "agent cannot use any requested navigation domain"};
    return {std::move(compiled), {}};
}

} // namespace beyond_the_stars::runtime_detail
