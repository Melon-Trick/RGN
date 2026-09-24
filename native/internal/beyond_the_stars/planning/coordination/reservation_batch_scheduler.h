#pragma once

#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <functional>

namespace beyond_the_stars::coordination_detail {
/// Internal transaction adapter. All bodies must already be at rest at points.front().
/// Destination vectors change only with publication; no allocation follows the commit.
struct MutableReservationRequest {
    std::uint64_t agent{};
    float radius{};
    std::vector<NavigationTimedPoint>* points{};
};
class ReservationBatchScheduler final {
public:
    /// Stable input-order priority, reusing the table's bounded departure search. Occupy every
    /// unplanned start and every arrived goal through the group's latest possible arrival.
    /// Align delays to quantum; preserve the original maximum total delay, and both point quotas.
    /// Try bounded lexicographic permutations after a refusal, starting with input order.
    /// Output remains in input order. This searches priorities on fixed routes, not CBS.
    [[nodiscard]] static NavigationReservationConflict
    schedule(NavigationReservations& table,
             std::uint64_t revision,
             std::span<const MutableReservationRequest> requests,
             double quantum,
             std::size_t maximumPoints,
             std::size_t maximumPriorityOrders,
             const std::function<bool()>& continueSearch);
};
} // namespace beyond_the_stars::coordination_detail
