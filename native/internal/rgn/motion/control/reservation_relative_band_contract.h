#pragma once
#include <rgn/motion/control/reservation_difference_bounds_contract.h>

#include <concepts>
#include <cstddef>
#include <optional>
#include <span>
namespace rgn::coordination_detail {
struct ReservationRelativeDelayBand {
    std::size_t first{}, second{};
    ReservationDifferenceBound lower{}, upper{};
    std::size_t firstRoute{}, secondRoute{};
};
struct ReservationRelativeBandQuery {
    std::size_t first{}, second{};
    ReservationDifferenceBound relative{};
    std::size_t firstRoute{}, secondRoute{};
};
struct ReservationRelativeBandCertificate {
    ReservationRelativeDelayBand band;
    bool cached{};
};
// Read-only synchronous borrowed cache and already certified relative domain.
// max <= INT64_MAX/4, relative in [-max,max], admitted agent/route identities.
// Return the complete contiguous unsafe integer component containing relative,
// or null if the unchanged charged full oracle finds relative clear. Never bridge
// a safe tick: different segment pairs can produce disconnected components.
// Cached means the identical keyed component is present in the supplied cache;
// orchestration owns PMR insertion after successful certification. No allocation,
// mutation, publication or retained reference/callback here. Each examined cache
// record is charged, all physical queries use the caller's charged oracle.
// Exceptions propagate without a partial certificate or cache modification.
template <class Policy, class Conflict, class Expand>
concept ReservationRelativeBandCertification =
    requires(const Policy& policy,
             std::span<const ReservationRelativeDelayBand> cache,
             ReservationRelativeBandQuery query,
             ReservationDifferenceBound maximum,
             const Conflict& conflict,
             const Expand& expand) {
        { conflict(query.first, query.second, query.relative) } -> std::same_as<bool>;
        { expand() } -> std::same_as<void>;
        {
            policy(cache, query, maximum, conflict, expand)
        } -> std::same_as<std::optional<ReservationRelativeBandCertificate>>;
    };
} // namespace rgn::coordination_detail
