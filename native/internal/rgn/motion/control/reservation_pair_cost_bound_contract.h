#pragma once
#include <rgn/motion/control/reservation_pair_estimate_contract.h>
namespace rgn::coordination_detail {
// Fixed-route scalar relaxation on an admitted immutable snapshot/window.
// Earliest options and conflict existence use borrowed common services. Arrival
// costs use a common positive departure quantum in the same time units; delaying
// either agent by one tick adds the same cost. Unary holes beyond the first
// feasible options and other pair bands are deliberately relaxed. An exact
// value refers to this relaxation, not a fully feasible global optimum; only
// exact noPath excludes the pair throughout the validated window. Partial
// ceilings must never acquire exact completeness. No storage, allocation,
// callback or geometry escapes; each radial step owns its existing work check.
template <class Strategy, class Context>
concept CbsPairCostBoundStrategy = requires(const Strategy& strategy,
                                            Context& context,
                                            std::size_t a,
                                            std::size_t b,
                                            motion_detail::ReservationDepartureOption first,
                                            motion_detail::ReservationDepartureOption second,
                                            std::size_t maximum,
                                            double ceiling) {
    { strategy(context, a, b, first, second, maximum, ceiling) } -> std::same_as<CbsPairEstimate>;
};
// Receives already validated earliest options within [0,maximum], after the
// common initial conflict is certified and the unary cost is below the ceiling.
// Relative shifts require the domain's existing dyadic/hold eligibility proof.
// Preserve canonical first-side precedence on equal escape radius and the
// scalar cutoff protocol; no feasible schedule is certified here.
template <class Strategy, class Context>
concept CbsPairExclusionBoundStrategy = CbsPairCostBoundStrategy<Strategy, Context>;
} // namespace rgn::coordination_detail
