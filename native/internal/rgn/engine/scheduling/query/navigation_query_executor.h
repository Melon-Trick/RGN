#pragma once

#include <rgn/engine/scheduling/query/scheduled_navigation_query.h>

#include <cstdint>
#include <optional>

namespace rgn::runtime_detail {

struct NavigationQueryExecutionResult {
    NavigationQueryState state{NavigationQueryState::failed};
    PathResult path;
    std::uint64_t executionNanoseconds{};
};

class NavigationQueryExecutor final {
public:
    [[nodiscard]] static std::optional<NavigationQueryExecutionResult>
    preflight(const ScheduledNavigationQuery& scheduled, std::uint64_t queueWaitNanoseconds);
    [[nodiscard]] static NavigationQueryExecutionResult
    execute(const ScheduledNavigationQuery& scheduled);
};

} // namespace rgn::runtime_detail
