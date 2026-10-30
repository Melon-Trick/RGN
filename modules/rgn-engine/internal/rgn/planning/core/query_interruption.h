#pragma once
#include <rgn/framework/execution/cooperative_control.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <chrono>

namespace rgn::query_detail {
/// Inherit only interruption obligations, retaining signal owners in insertion
/// order through QueryControl's existing deduplication contract. The earliest
/// absolute deadline wins; no clock is read and no flag/observer is invoked.
/// Primary caller signal, observer, memory ledger and work quotas stay with
/// their owners. In particular, this is not a grant or a work-credit refund.
/// Self-composition is valid: the primary is retained before iterating the
/// runtime collection; every later insertion is then already a duplicate.
/// Allocation failure propagates after the deadline and any retained prefix,
/// exactly like the original inline composition. Do not mutate either control
/// concurrently; flag values alone may change atomically while work executes.
/// For s source runtime slots and t existing target slots, the unchanged linear
/// deduplication costs O((s+1)*(t+s+1)) time, O(1) local space and up to O(s+1)
/// additional retained signal entries; vector allocation/reclamation is excluded.
/// This extraction does not claim an asymptotic or measured CPU improvement.
inline void inheritQueryInterruption(QueryControl& target, const QueryControl& source) {
    target.deadline = std::min(target.deadline, source.deadline);
    target.addRuntimeCancellationFlag(source.cancellationFlag);
    for (const auto& flag : source.runtimeCancellationFlags)
        target.addRuntimeCancellationFlag(flag);
}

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
