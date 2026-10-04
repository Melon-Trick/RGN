#pragma once
#include <rgn/motion/control/reservation_difference_bounds_contract.h>

#include <concepts>
#include <cstddef>
namespace rgn::coordination_detail {
struct ReservationDifferenceEdge {
    std::size_t from{}, to{};
    ReservationDifferenceBound gap{};
};
enum class ReservationDifferenceConstraintStatus {
    redundant,
    contradiction,
    closure
};
struct ReservationPreparedDifferenceConstraint {
    ReservationDifferenceEdge edge;
    ReservationDifferenceConstraintStatus status;
};
// Pure admission on an already closed parent snapshot, admitted edge indices
// and tick cap <= INT64_MAX/4. No mutation/PMR/callback/work or geometry.
// Contradiction is definitive; closure still may exceed the finite cap.
// A prepared decision is consumed on the unchanged matrix or an exact clone
// before any other insertion. It retains values only, no view or resource.
// Common orchestration charges exactly once before admission and once per
// closure cell; splitting can then reject a contradiction before cloning.
template <class Policy, class View>
concept ReservationDifferenceConstraintAdmission =
    ReservationDifferenceBoundsReadView<View>
    && requires(const Policy& policy,
                View view,
                ReservationDifferenceEdge edge,
                ReservationDifferenceBound maximum) {
           { policy(view, edge, maximum) } -> std::same_as<ReservationPreparedDifferenceConstraint>;
       };
} // namespace rgn::coordination_detail
