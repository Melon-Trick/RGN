#pragma once

#include <rgn/motion/control/cbs/pairs/pair_geometry.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/cbs/pairs/contact_contract.h>

namespace rgn::coordination_detail {
// Consume either contact contract without changing its time/order semantics.
// Record exactly one successful witness, including time zero. Clearance and
// exceptions leave the previous diagnostic intact; already charged work remains.
// The identity comes from the participant, not the selected alternative's index.
template <class Query, class Expand>
    requires CbsPairContactOracle<Query, Expand>
[[nodiscard]] std::optional<double>
testCbsPairContact(const CbsPairGeometry& geometry,
                   std::size_t a,
                   motion_detail::ReservationDepartureOption first,
                   std::size_t b,
                   motion_detail::ReservationDepartureOption second,
                   const Query& query,
                   const Expand& expand,
                   NavigationReservationCbsMetrics& metrics,
                   NavigationReservationRecovery& result) {
    const auto hit = query(geometry.view(a, first),
                           geometry.view(b, second),
                           geometry.radius(a, first, b, second),
                           expand);
    if (hit) {
        ++metrics.conflictWitnesses;
        result.conflict = {ReservationStatus::conflict,
                           geometry.agents.routes(b).front().execution.identity,
                           *hit};
    }
    return hit;
}
} // namespace rgn::coordination_detail
