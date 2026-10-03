#pragma once

#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/reservation_cbs_occupancy.h>

namespace rgn::coordination_detail {
// Diagnostics consume the occupancy contract independently of its geometry.
// Each rejection records one witness; only a retained third party replaces the
// previous diagnostic. Exceptions publish no diagnostic or conflict-witness count;
// work already charged by the borrowed oracle remains charged.
template <CbsOccupancyOracle Oracle>
[[nodiscard]] bool acceptCbsOccupancy(const Oracle& oracle,
                                      std::size_t agent,
                                      motion_detail::ReservationDepartureOption option,
                                      std::span<const CbsFixedOccupancy> restrictions,
                                      NavigationReservationCbsMetrics& metrics,
                                      NavigationReservationRecovery& result) {
    const auto check = oracle.check(agent, option, restrictions);
    if (!check.accepted) {
        ++metrics.conflictWitnesses;
        if (check.retainedConflict)
            result.conflict = *check.retainedConflict;
    }
    return check.accepted;
}
} // namespace rgn::coordination_detail
