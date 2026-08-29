#pragma once

#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>

#include <cstddef>
#include <cstdint>

namespace beyond_the_stars::runtime_detail {

class NavigationQueryMetrics final {
public:
    void recordSubmission(std::size_t queued) noexcept;
    void recordRejection() noexcept;
    void recordDequeue(std::uint64_t queueWaitNanoseconds) noexcept;
    void recordCompletion(
        NavigationQueryState state,
        std::uint64_t executionNanoseconds) noexcept;
    void recordAbandoned(std::size_t count) noexcept;

    [[nodiscard]] NavigationQuerySchedulerStats snapshot() const noexcept;

private:
    NavigationQuerySchedulerStats stats_;
};

} // namespace beyond_the_stars::runtime_detail
