#pragma once
#include <rgn/framework/execution/cooperative_control.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <chrono>

namespace rgn::query_detail {
// Cancellation wins over an expired deadline. Callers retain their own result diagnostics.
inline PathStatus interruptionStatus(execution_detail::CancellationView signals,
                                     std::chrono::steady_clock::time_point deadline) noexcept {
    const auto interruption = execution_detail::interruption(signals, deadline);
    if (interruption == execution_detail::Interruption::cancelled)
        return PathStatus::cancelled;
    if (interruption == execution_detail::Interruption::timedOut)
        return PathStatus::timedOut;
    return PathStatus::success;
}
inline PathStatus interruptionStatus(const QueryControl& control) noexcept {
    return interruptionStatus({control.cancellationFlag.get(), control.runtimeCancellationFlags},
                              control.deadline);
}
} // namespace rgn::query_detail
