#pragma once

#include <rgn/planning/coordination/navigation_reservations.h>

#include <functional>
#include <memory>

namespace rgn::coordination_detail {
/// Internal transaction adapter. All bodies must already be at rest at points.front().
/// Destination vectors change only with publication; no allocation follows the commit.
struct MutableReservationRequest {
    std::uint64_t agent{};
    float radius{};
    std::vector<NavigationTimedPoint>* points{};
};
class ReservationBatchScheduler final {
    class Preparation;

public:
    /// Coherent private table for evaluating alternatives without publishing them. The caller
    /// owns the snapshot; every later admission into the live table must still be checked.
    [[nodiscard]] static std::shared_ptr<NavigationReservations>
    snapshot(const NavigationReservations& table);

    /// Stable input-order priority, reusing the table's bounded departure search. Occupy every
    /// unplanned start and every arrived goal through the group's latest possible arrival.
    /// Align delays to quantum; preserve the original maximum total delay, and both point quotas.
    /// Try bounded lexicographic permutations after a refusal, starting with input order.
    /// Output remains in input order. This searches priorities on fixed routes, not CBS.
    /// continueSearch is an internal cooperative poll while the table is uniquely locked;
    /// it must not invoke host code, mutate inputs or reenter this table. Exceptions propagate
    /// with public table and point vectors unchanged.
    [[nodiscard]] static NavigationReservationConflict
    schedule(NavigationReservations& table,
             std::uint64_t revision,
             std::span<const MutableReservationRequest> requests,
             double quantum,
             std::size_t maximumPoints,
             std::size_t maximumPriorityOrders,
             const std::function<bool()>& continueSearch);
};
} // namespace rgn::coordination_detail
