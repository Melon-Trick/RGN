#pragma once
#include <rgn/motion/control/reservation_pair_cost_bound_contract.h>

#include <concepts>
#include <cstddef>
#include <optional>
namespace rgn::coordination_detail {
// A copied certificate for the same admitted options/routes/window as the query.
// When radius exists, every feasible descendant delays at least one of the two
// options by radius ticks. The two componentwise lower corners are therefore
// (first+radius, second) and (first, second+radius); discard a corner only when
// its delayed tick exceeds maximum. No addition is performed before that check.
// This proves a union of lower orthants, not a feasible departure or an additive
// floating cost gain. A consumer must use its canonical whole objective.
// The radius can accompany a partial scalar ceiling: all smaller relative
// displacements were already excluded, although neither corner was tested yet.
// An absent radius conveys no component certificate. Exact scalar noPath remains
// the existing whole-window proof. No callback, geometry, allocation or mode is
// retained. Inputs require the existing relative/dyadic/hold eligibility proof.
struct CbsPairEscapeEstimate {
    CbsPairEstimate scalar;
    std::optional<std::size_t> radius;
};
template <class Strategy, class Context>
concept CbsPairEscapeStrategy = requires(const Strategy& strategy,
                                         Context& context,
                                         std::size_t a,
                                         std::size_t b,
                                         motion_detail::ReservationDepartureOption first,
                                         motion_detail::ReservationDepartureOption second,
                                         std::size_t maximum,
                                         double ceiling) {
    {
        strategy(context, a, b, first, second, maximum, ceiling)
    } -> std::same_as<CbsPairEscapeEstimate>;
};
} // namespace rgn::coordination_detail
