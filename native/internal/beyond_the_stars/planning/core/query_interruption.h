#pragma once
#include <beyond_the_stars/framework/execution/cooperative_control.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

namespace beyond_the_stars::query_detail {
// Cancellation wins over an expired deadline. Callers retain their own result diagnostics.
inline PathStatus interruptionStatus(const QueryControl& control) noexcept {
    const auto interruption = execution_detail::interruption(
        {control.cancellationFlag.get(), control.runtimeCancellationFlags}, control.deadline);
    if (interruption == execution_detail::Interruption::cancelled)
        return PathStatus::cancelled;
    if (interruption == execution_detail::Interruption::timedOut)
        return PathStatus::timedOut;
    return PathStatus::success;
}
} // namespace beyond_the_stars::query_detail
