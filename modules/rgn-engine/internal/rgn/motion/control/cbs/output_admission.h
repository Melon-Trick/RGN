#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>
#include <utility>

namespace rgn::coordination_detail {
// Extent of the escaping standard-vector payload, excluding allocator metadata
// and PMR search/trajectory scratch. Counts are already certified by the search.
// No allocation or mutation; absence means the byte extent is unrepresentable.
[[nodiscard]] inline std::optional<std::size_t>
cbsOutputBytes(std::size_t agents, std::size_t points, bool selectedRoutes) {
    if (points > std::numeric_limits<std::size_t>::max() / sizeof(NavigationTimedPoint)
        || agents > std::numeric_limits<std::size_t>::max() / sizeof(NavigationMotionSchedule))
        return std::nullopt;
    const auto pointBytes = points * sizeof(NavigationTimedPoint);
    const auto scheduleBytes = agents * sizeof(NavigationMotionSchedule);
    if (scheduleBytes > std::numeric_limits<std::size_t>::max() - pointBytes)
        return std::nullopt;
    const auto routeBytes = selectedRoutes ? agents * sizeof(std::size_t) : 0;
    if (routeBytes > std::numeric_limits<std::size_t>::max() - pointBytes - scheduleBytes)
        return std::nullopt;
    return pointBytes + scheduleBytes + routeBytes;
}

// Synchronous admission lease, not ownership of the returned standard vectors.
// Keep it alive through materialization and the final execution check. Destruction
// releases shared then local admission, including on exceptions/cancellation.
struct CbsOutputAdmission {
    RetainedMemoryBudget::Reservation local;
    std::optional<RetainedMemoryBudget::Reservation> shared;
};

// Borrow both ledgers; admit local then shared before any output allocation.
// Under the participant lock, tryReserve must never invoke host reclamation.
// Refusal/overflow throws budgetExceeded and rolls back admission. Update peak
// only after both ledgers accept; this adds no work/node charge or callback.
[[nodiscard]] inline CbsOutputAdmission admitCbsOutput(std::size_t agents,
                                                       std::size_t points,
                                                       bool selectedRoutes,
                                                       const RetainedMemoryBudget& local,
                                                       const RetainedMemoryBudget* shared,
                                                       std::size_t& peak) {
    const auto bytes = cbsOutputBytes(agents, points, selectedRoutes);
    if (!bytes)
        throw query_detail::QueryFailure(PathStatus::budgetExceeded);
    auto localCharge = local.tryReserve(*bytes);
    if (!localCharge)
        throw query_detail::QueryFailure(PathStatus::budgetExceeded);
    auto sharedCharge =
        shared ? shared->tryReserve(*bytes) : std::optional<RetainedMemoryBudget::Reservation>{};
    if (shared && !sharedCharge)
        throw query_detail::QueryFailure(PathStatus::budgetExceeded);
    peak = std::max(peak, local.used());
    return {std::move(*localCharge), std::move(sharedCharge)};
}
} // namespace rgn::coordination_detail
