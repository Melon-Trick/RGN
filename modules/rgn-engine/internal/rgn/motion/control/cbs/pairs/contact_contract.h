#pragma once

#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <concepts>
#include <optional>

namespace rgn::coordination_detail {
enum class CbsPairContactOrder {
    witness,
    first
};

// Synchronous, charged contact certificate over borrowed indexed trajectories.
// A hit is a real continuous contact; absence certifies clearance of both full
// views. Exceptions propagate without a certificate. Queries own no diagnostics
// or publication. This common contract promises existence, not earliest time.
template <class Query, class Expand>
concept CbsPairContactOracle = requires(const Query& query,
                                        ReservationTrajectoryIndex::View first,
                                        ReservationTrajectoryIndex::View second,
                                        framework_detail::LinearRadiusSum radius,
                                        const Expand& expand) {
    { query(first, second, radius, expand) } -> std::same_as<std::optional<double>>;
};

// Refine the certificate for consumers that need the earliest contact. A real
// witness query cannot substitute for this stronger ordering guarantee.
template <class Query, class Expand>
concept CbsFirstContactOracle = CbsPairContactOracle<Query, Expand> && requires {
    requires Query::contactOrder == CbsPairContactOrder::first;
};
} // namespace rgn::coordination_detail
