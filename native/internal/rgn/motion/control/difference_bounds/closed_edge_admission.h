#pragma once
#include <rgn/motion/control/reservation_difference_constraint_contract.h>
namespace rgn::coordination_detail {
struct ReservationClosedEdgeAdmission {
    template <ReservationDifferenceBoundsReadView View>
    ReservationPreparedDifferenceConstraint operator()(View view,
                                                       ReservationDifferenceEdge edge,
                                                       ReservationDifferenceBound maximum) const {
        using Status = ReservationDifferenceConstraintStatus;
        if (edge.gap <= view.get(edge.from, edge.to))
            return {edge, Status::redundant};
        if (edge.gap > maximum || edge.gap + view.get(edge.to, edge.from) > 0)
            return {edge, Status::contradiction};
        return {edge, Status::closure};
    }
};
} // namespace rgn::coordination_detail
