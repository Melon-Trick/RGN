#pragma once

#include <rgn/motion/control/reservation_departure_options.h>

#include <concepts>
#include <optional>
#include <span>

namespace rgn::coordination_detail {
// Borrowed synchronous work admission. Each completed call admits one unit;
// refusal/control/host exceptions do not admit it. Already admitted work is
// retained across domain restarts. No search allocation or publication here.
template <class Admission>
concept CbsWorkAdmission = requires(const Admission& admission) {
    { admission() } -> std::same_as<void>;
};

// Finite nonnegative physical arrival cost in seconds for an admitted option,
// measured from the captured clock. Exceptions reject the objective. A shared
// horizon/goal hold is not travel cost; no charge or input mutation belongs here.
template <class Objective>
concept CbsArrivalObjective = requires(const Objective& objective,
                                       std::size_t agent,
                                       motion_detail::ReservationDepartureOption option) {
    { objective(agent, option) } -> std::same_as<double>;
};

// Validate an admitted complete node before conflict selection. Options cover
// the borrowed participants and use validated route indices. Exceptions reject
// the node; this boundary owns no frontier, work charges or diagnostics.
template <class Admission>
concept CbsNodeAdmission =
    requires(const Admission& admission,
             std::span<const motion_detail::ReservationDepartureOption> options) {
        { admission(options) } -> std::same_as<void>;
    };

// Option-level pair existence certificate: true/an engaged contact means a real
// collision; false/absence certifies both complete admitted trajectories clear.
// The relative domain returns existence only, ordinary geometry a contact time.
// This search port never consumes the time. Charges/diagnostics remain in the service.
template <class Oracle>
concept CbsPairConflictOracle = requires(const Oracle& oracle,
                                         std::size_t a,
                                         std::size_t b,
                                         motion_detail::ReservationDepartureOption first,
                                         motion_detail::ReservationDepartureOption second) {
    requires std::same_as<decltype(oracle(a, first, b, second)), bool>
                 || std::same_as<decltype(oracle(a, first, b, second)), std::optional<double>>;
};
} // namespace rgn::coordination_detail
