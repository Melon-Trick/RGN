#pragma once

#include <beyond_the_stars/navigation/runtime/query_scheduler/scheduled_navigation_query.h>

#include <cstdint>
#include <optional>

namespace beyond_the_stars::runtime_detail {

struct NavigationQueryExecutionResult {
    NavigationQueryState state{NavigationQueryState::failed};
    PathResult path;
    std::uint64_t executionNanoseconds{};
};

class NavigationQueryExecutor final {
public:
    [[nodiscard]] static std::optional<NavigationQueryExecutionResult>
    preflight(
        const ScheduledNavigationQuery& scheduled,
        std::uint64_t queueWaitNanoseconds);
    [[nodiscard]] static NavigationQueryExecutionResult execute(
        const ScheduledNavigationQuery& scheduled);
};

} // namespace beyond_the_stars::runtime_detail
