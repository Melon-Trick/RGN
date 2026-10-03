#pragma once

#include <rgn/motion/control/reservation_departure_options.h>

#include <concepts>
#include <cstddef>
#include <optional>
#include <span>

namespace rgn::coordination_detail {
struct CbsFixedOccupancy {
    std::size_t agent{};
    motion_detail::ReservationDepartureOption option;
};
struct CbsOccupancyCheck {
    bool accepted{};
    // Only retained third-party occupancy supplies a diagnostic witness. A
    // rejected participant restriction leaves the previous diagnostic intact.
    std::optional<NavigationReservationConflict> retainedConflict;
};
// Borrow validated catalogs and synchronous services under the table read lock.
// Check retained occupants before fixed participants, skipping the candidate's
// own restriction. Accepted checks have no witness. Rejections are certified by
// the supplied charged trajectory oracle; control/allocation failures propagate.
// No metrics, publication, input mutation or retained callbacks belong to check.
template <class Oracle>
concept CbsOccupancyOracle = requires(const Oracle& oracle,
                                      std::size_t agent,
                                      motion_detail::ReservationDepartureOption option,
                                      std::span<const CbsFixedOccupancy> restrictions) {
    { oracle.check(agent, option, restrictions) } -> std::same_as<CbsOccupancyCheck>;
};

} // namespace rgn::coordination_detail
