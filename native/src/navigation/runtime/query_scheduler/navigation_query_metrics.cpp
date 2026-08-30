#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>
#include <beyond_the_stars/navigation/runtime/query_scheduler/navigation_query_metrics.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace beyond_the_stars::runtime_detail {

void NavigationQueryMetrics::recordSubmission(std::size_t queued) noexcept {
    stats_.queued = queued;
    ++stats_.submitted;
    stats_.queueHighWatermark = std::max(stats_.queueHighWatermark, queued);
}

void NavigationQueryMetrics::recordRejection() noexcept {
    ++stats_.rejected;
}

void NavigationQueryMetrics::recordDequeue(std::uint64_t queueWaitNanoseconds) noexcept {
    if (stats_.queued > 0)
        --stats_.queued;
    ++stats_.running;
    stats_.totalQueueWaitNanoseconds += queueWaitNanoseconds;
}

void NavigationQueryMetrics::recordCompletion(NavigationQueryState state,
                                              std::uint64_t executionNanoseconds) noexcept {
    if (stats_.running > 0)
        --stats_.running;
    ++stats_.completed;
    if (state == NavigationQueryState::cancelled)
        ++stats_.cancelled;
    if (state == NavigationQueryState::timedOut)
        ++stats_.timedOut;
    stats_.totalExecutionNanoseconds += executionNanoseconds;
}

void NavigationQueryMetrics::recordAbandoned(std::size_t count) noexcept {
    stats_.queued = count <= stats_.queued ? stats_.queued - count : 0;
    stats_.completed += count;
    stats_.cancelled += count;
}

NavigationQuerySchedulerStats NavigationQueryMetrics::snapshot() const noexcept {
    return stats_;
}

} // namespace beyond_the_stars::runtime_detail
