#pragma once
#include <rgn/motion/control/reservation_fixed_pair_envelope_contract.h>

namespace rgn::coordination_detail {
// Lower bound in the caller's canonical WHOLE objective, never an additive
// pair gain. Complete means every permitted route pair has a component proof
// or exact noPath, not that a corner is feasible or a scalar minimum exact.
// Incomplete coverage publishes no cost. Complete without cost proves empty.
struct CbsRoutePairEnvelopeEstimate {
    std::optional<double> cost;
    bool complete{true};
};
// Same immutable domain/window as the query. Own admission/cancellation for
// every probe; no scalar cache may manufacture options or component radii.
// A cutoff may weaken a component proof but cannot suppress route coverage.
template <class Oracle>
concept CbsFixedPairEnvelopeOracle = requires(const Oracle& oracle,
                                              motion_detail::ReservationDepartureOption first,
                                              motion_detail::ReservationDepartureOption second,
                                              double ceiling) {
    { oracle(first, second, ceiling) } -> std::same_as<CbsFixedPairEnvelopeEstimate>;
};
// Evaluate all actors in their native canonical fold, replacing only a/b by
// the corner and relaxing other constraints at their admitted unary minima.
// Finite nonnegative arrival costs, monotone in departure ticks; same snapshot,
// route identities and quantum throughout. A corner need not be feasible.
// Any required work/cancellation during the fold belongs to this port.
template <class Objective>
concept CbsPairEnvelopeWholeObjective = requires(const Objective& objective,
                                                 std::size_t a,
                                                 std::size_t b,
                                                 const CbsPairDepartureCorner& corner) {
    { objective(a, b, corner) } -> std::same_as<double>;
};
template <class Strategy, class Oracle, class Objective>
concept CbsRoutePairEnvelopeStrategy = requires(const Strategy& strategy,
                                                const CbsRoutePairQuery& query,
                                                const Oracle& oracle,
                                                const Objective& objective) {
    { strategy(query, oracle, objective) } -> std::same_as<CbsRoutePairEnvelopeEstimate>;
};
} // namespace rgn::coordination_detail
