#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>
#include <beyond_the_stars/navigation/runtime/query_scheduler/navigation_query_executor.h>
#include <beyond_the_stars/navigation/runtime/query_scheduler/scheduled_navigation_query.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <optional>
#include <utility>

namespace beyond_the_stars::runtime_detail {
namespace {

NavigationQueryState stateFor(const PathResult& result) noexcept {
    if (result.status == PathStatus::cancelled)
        return NavigationQueryState::cancelled;
    if (result.status == PathStatus::timedOut)
        return NavigationQueryState::timedOut;
    return result ? NavigationQueryState::succeeded : NavigationQueryState::failed;
}

} // namespace

std::optional<NavigationQueryExecutionResult>
NavigationQueryExecutor::preflight(const ScheduledNavigationQuery& scheduled,
                                   std::uint64_t queueWaitNanoseconds) {
    const auto& query = scheduled.query;
    const auto callerCancellation = query.options.execution.cancellationFlag;
    if (scheduled.control->cancellationRequested()
        || (callerCancellation && callerCancellation->load())) {
        return NavigationQueryExecutionResult{
            NavigationQueryState::cancelled,
            {PathStatus::cancelled, {}, "query cancelled before execution"},
            0};
    }
    if (query.maximumQueueWait.count() > 0
        && queueWaitNanoseconds >= static_cast<std::uint64_t>(
               std::chrono::duration_cast<std::chrono::nanoseconds>(query.maximumQueueWait)
                   .count())) {
        return NavigationQueryExecutionResult{
            NavigationQueryState::timedOut,
            {PathStatus::timedOut, {}, "query exceeded its queue-wait budget"},
            0};
    }
    return std::nullopt;
}

NavigationQueryExecutionResult
NavigationQueryExecutor::execute(const ScheduledNavigationQuery& scheduled) {
    QueryOptions options = scheduled.query.options;
    options.execution.cancellationFlag = scheduled.control->cancellationFlag();
    if (scheduled.query.maximumRuntime.count() > 0) {
        const auto schedulerDeadline =
            std::chrono::steady_clock::now() + scheduled.query.maximumRuntime;
        options.execution.deadline = std::min(options.execution.deadline, schedulerDeadline);
    }

    const auto started = std::chrono::steady_clock::now();
    PathResult result = scheduled.query.snapshot->findPath(scheduled.query.start,
                                                           scheduled.query.goal,
                                                           options,
                                                           scheduled.query.maximumInterVolumeGap);
    const auto elapsed =
        static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                       std::chrono::steady_clock::now() - started)
                                       .count());
    const NavigationQueryState state = stateFor(result);
    return {state, std::move(result), elapsed};
}

} // namespace beyond_the_stars::runtime_detail
