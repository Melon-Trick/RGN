#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounds_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/constraint_contract.h>

#include <concepts>
#include <cstddef>

namespace rgn::coordination_detail {
// Consume an admitted decision on the unchanged CLOSED parent or its exact
// mutable clone. Admission bounded arithmetic/indices/extent; maximum <=
// INT64_MAX/4. True leaves the exact closed child and all cells <= maximum.
// False certifies contradiction/cap; partial changes remain transient. Charge
// every inspected relaxation; control exceptions propagate, no view/callback
// escape, no canonical key or published matrix may be mutated here.
template <class Policy, class View, class Expand>
concept ReservationDifferenceEdgeClosure =
    ReservationDifferenceBoundsView<View>
    && requires(const Policy& policy,
                View view,
                std::size_t count,
                ReservationDifferenceBound maximum,
                ReservationPreparedDifferenceConstraint prepared,
                const Expand& expand) {
           { expand() } -> std::same_as<void>;
           { policy(view, count, maximum, prepared, expand) } -> std::same_as<bool>;
       };
} // namespace rgn::coordination_detail
