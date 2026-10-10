#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounds_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/constraint_contract.h>

#include <concepts>
#include <cstddef>

namespace rgn::coordination_detail {
// Stronger than arbitrary propagation: current ticks satisfy the CLOSED parent,
// the prepared edge was consumed on that parent's exact clone, closure finished
// successfully, and the borrowed view is the admitted CLOSED child. Ticks are
// in [0,maximum]; all arithmetic is admitted with maximum <= INT64_MAX/4.
// Return the least feasible envelope for finite monotone unary departure sets,
// or false on exhausted unary/cap. Raises install the least admitted departure
// at/after the request. Inspected edges and work-list pops are charged; exceptions
// propagate, partial ticks remain transient. No storage/callback escapes.
template <class Policy, class View, class Tick, class Raise, class Expand>
concept ReservationSeededDeparturePropagation =
    ReservationDifferenceBoundsReadView<View>
    && requires(const Policy& policy,
                View view,
                std::size_t count,
                ReservationDifferenceBound maximum,
                ReservationPreparedDifferenceConstraint prepared,
                const Tick& tick,
                const Raise& raise,
                const Expand& expand) {
           { tick(count) } -> std::same_as<std::size_t>;
           { raise(count, count) } -> std::same_as<bool>;
           { expand() } -> std::same_as<void>;
           { policy(view, count, maximum, prepared, tick, raise, expand) } -> std::same_as<bool>;
       };
} // namespace rgn::coordination_detail
