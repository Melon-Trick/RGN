#pragma once

#include <rgn/motion/control/reservation_candidate_view.h>
#include <rgn/motion/control/reservation_cbs_search_admission.h>
#include <rgn/planning/core/query_failure.h>

namespace rgn::coordination_detail {
// Implements CbsNodeAdmission: selected knots plus one initial hold for each
// nonzero departure must fit the admitted remaining point capacity. Catalogs
// and complete options are validated borrowed views. No allocation, charge,
// diagnostic or publication; subtraction preserves bounded accumulation.
class CbsPointAdmission {
public:
    CbsPointAdmission(motion_detail::ReservationCandidateView agents, std::size_t maximumPoints)
        : agents_(agents), maximumPoints_(maximumPoints) {}

    void operator()(std::span<const motion_detail::ReservationDepartureOption> options) const {
        std::size_t points{};
        for (std::size_t agent = 0; agent < agents_.size(); ++agent) {
            const auto count = agents_.routes(agent)[options[agent].route].schedule.points.size()
                               + (options[agent].tick > 0 ? 1 : 0);
            if (count > maximumPoints_ - points)
                throw query_detail::QueryFailure(PathStatus::budgetExceeded);
            points += count;
        }
    }

private:
    motion_detail::ReservationCandidateView agents_;
    std::size_t maximumPoints_;
};
} // namespace rgn::coordination_detail
