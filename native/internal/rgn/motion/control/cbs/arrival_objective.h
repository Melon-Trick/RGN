#pragma once

#include <rgn/motion/control/reservation_candidate_view.h>
#include <rgn/motion/control/reservation_cbs_search_admission.h>
#include <rgn/planning/core/query_failure.h>

#include <cmath>

namespace rgn::coordination_detail {
// Implements CbsArrivalObjective using the shared final-rest knot objective.
// Borrow admitted catalogs under the snapshot lock; quantum/clock are immutable
// admitted values. Reject overflow or negative elapsed time without work charge.
class CbsArrivalCost {
public:
    CbsArrivalCost(motion_detail::ReservationCandidateView agents, double quantum, double seconds)
        : agents_(agents), quantum_(quantum), seconds_(seconds) {}

    [[nodiscard]] double operator()(std::size_t agent,
                                    motion_detail::ReservationDepartureOption option) const {
        const auto value =
            motion_detail::reservationArrival(agents_.routes(agent), option, quantum_) - seconds_;
        if (!std::isfinite(value) || value < 0)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        return value;
    }

private:
    motion_detail::ReservationCandidateView agents_;
    double quantum_, seconds_;
};
} // namespace rgn::coordination_detail
