#pragma once
#include <rgn/motion/control/reservation_pair_estimate_contract.h>
namespace rgn::coordination_detail {
// Same scalar identity/hash as the existing cache, with all public option bits retained.
struct CbsPairQueryIdentity {
    static CbsPairEstimateKey scalar(std::size_t a,
                                     std::size_t b,
                                     motion_detail::ReservationDepartureOption x,
                                     motion_detail::ReservationDepartureOption y) {
        return {a, b, x.route, y.route, x.tick, y.tick};
    }
    static std::size_t slot(const CbsPairEstimateKey& k) {
        return static_cast<std::size_t>(
            ((((k[0] * 131 + k[1]) * 67 + k[2]) * 67 + k[3]) * 131 + k[4]) * 131 + k[5]);
    }
};
} // namespace rgn::coordination_detail
