#pragma once

#include <BeyondTheStars/Navigation/Runtime/AgentRoutePlanner.h>

#include <optional>
#include <string>

namespace beyond_the_stars::runtime_detail {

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
    [[nodiscard]] static AgentRoutePolicyCompilation compile(
        const AgentRouteQuery& query);
};

} // namespace beyond_the_stars::runtime_detail
