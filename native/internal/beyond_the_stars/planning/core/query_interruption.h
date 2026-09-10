#pragma once
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <chrono>
namespace beyond_the_stars::query_detail {
// Cancellation wins over an expired deadline. Callers retain their own result diagnostics.
inline PathStatus interruptionStatus(const QueryControl& control) noexcept {
    if (control.cancellationRequested())
        return PathStatus::cancelled;
    if (std::chrono::steady_clock::now() >= control.deadline)
        return PathStatus::timedOut;
    return PathStatus::success;
}
} // namespace beyond_the_stars::query_detail
