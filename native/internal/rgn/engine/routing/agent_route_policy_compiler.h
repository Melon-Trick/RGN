#pragma once

#include <rgn/engine/routing/agent_route_planner.h>

#include <optional>
#include <string>

namespace rgn::runtime_detail {

struct CompiledAgentRoutePolicy {
    QueryOptions pathfinding;
    MultiDomainSettings routing;
};

struct AgentRoutePolicyCompilation {
    std::optional<CompiledAgentRoutePolicy> policy;
    std::string error;
};

class AgentRoutePolicyCompiler final {
public:
    [[nodiscard]] static AgentRoutePolicyCompilation compile(const AgentRouteQuery& query);
};

} // namespace rgn::runtime_detail
