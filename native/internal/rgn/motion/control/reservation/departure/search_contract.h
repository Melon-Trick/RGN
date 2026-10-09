#pragma once

#include <rgn/motion/control/reservation/departure/options.h>

#include <concepts>
#include <optional>

namespace rgn::motion_detail {
// Pure conservative seed for an admitted finite catalog. Inputs are absolute
// arrival times in seconds, a positive finite quantum and inclusive tick cap.
// Return no seed only when no in-cap option can follow the strict threshold.
// Otherwise retain the possible floating-point tie and leave the actual
// arrival/route/tick comparison to the enumerator. No callbacks, storage or
// work credit; value inputs only, synchronous and reentrant.
template <class Seed>
concept ReservationDepartureTickSeed =
    requires(const Seed& seed, double threshold, double base, double quantum, std::size_t maximum) {
        { seed(threshold, base, quantum, maximum) } -> std::same_as<std::optional<std::size_t>>;
    };

// Earliest accepted option of one admitted route, after a strict exclusion and
// before an optional canonical ceiling. Caller supplies the inclusive physical
// wait cap; route index, knots and optional options refer to this borrowed
// immutable catalog. Order is arrival/route/tick, never the hold horizon.
// Each inspected option is charged before objective/acceptance checks. A
// ceiling rejection is charged too. Exceptions propagate immediately; no
// allocator, retained callback, publication or third-party geometry here.
template <class Search, class Accept, class Expand>
concept ReservationRouteDepartureSearch =
    requires(const Search& search,
             std::span<const NavigationPreparedReservation> routes,
             std::size_t route,
             std::optional<ReservationDepartureOption> after,
             std::optional<ReservationDepartureOption> ceiling,
             std::size_t maximum,
             double quantum,
             const Accept& accept,
             const Expand& expand,
             ReservationDepartureOption option) {
        { accept(option) } -> std::same_as<bool>;
        { expand() } -> std::same_as<void>;
        {
            search(routes, route, after, ceiling, maximum, quantum, accept, expand)
        } -> std::same_as<std::optional<ReservationDepartureOption>>;
    };
} // namespace rgn::motion_detail
