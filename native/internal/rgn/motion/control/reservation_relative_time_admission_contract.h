#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/reservation_candidate_view.h>

#include <concepts>
#include <cstddef>
#include <optional>
namespace rgn::coordination_detail {
struct CbsRelativeTimeQuery {
    motion_detail::ReservationCandidateView agents;
    std::size_t maximum, maximumBound;
    double quantum, horizon, seconds;
};
struct CbsRelativeTimeCertificate {
    std::optional<framework_detail::ExactDyadicSumCertificate> exactObjective;
};
// Borrow already validated finite, ordered schedules and positive quantum under
// the same snapshot lock. Relative shifts require common starts and final rest.
// Absence refuses the relative domain; absence of exactObjective ONLY refuses
// exact pair aggregation and selects the conservative objective implementation.
// An exact proof applies to CbsArrivalCost on these catalogs/clock/tick window,
// never to arbitrary cost callbacks. Inspect every timestamp; preserve the
// existing per-agent/per-knot paid order, budget/cancellation and exceptions.
// No allocations, geometry queries, callback or snapshot retention. Thread's
// numeric mode must remain unchanged throughout the synchronous query.
template <class Strategy, class Expand>
concept CbsRelativeTimeAdmission =
    requires(const Strategy& strategy, CbsRelativeTimeQuery query, const Expand& expand) {
        { strategy(query, expand) } -> std::same_as<std::optional<CbsRelativeTimeCertificate>>;
    };
} // namespace rgn::coordination_detail
