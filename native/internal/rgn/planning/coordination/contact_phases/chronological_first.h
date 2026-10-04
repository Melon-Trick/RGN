#pragma once
#include <rgn/planning/coordination/reservation_contact_phase_contract.h>
namespace rgn::coordination_detail {
// Waiting/waiting ends no later than either moving start; a mixed intersection ends
// before both-moving starts. Return a certified hit from an earlier phase immediately.
// Leaves, spatial bounds and continuous roots stay in the shared indexed oracle.
struct ChronologicalFirstReservationContact {
    template <ReservationContactPhaseOracle Oracle>
    std::optional<double> operator()(bool firstWait, bool secondWait, const Oracle& oracle) const {
        if (firstWait && secondWait)
            if (const auto hit = oracle({true, true}))
                return hit;
        if (firstWait)
            if (const auto hit = oracle({true, false}))
                return hit;
        if (secondWait)
            if (const auto hit = oracle({false, true}))
                return hit;
        return oracle({false, false});
    }
};
} // namespace rgn::coordination_detail
