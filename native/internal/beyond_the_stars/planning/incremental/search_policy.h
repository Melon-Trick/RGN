#pragma once

#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <cstddef>
#include <limits>

namespace beyond_the_stars::incremental_detail {
inline constexpr auto noSearchFocus = std::numeric_limits<std::size_t>::max();

// Policies select preparation for the shared repair or batch kernel. A missing
// source requests a complete field; policies must preserve that sentinel.
// Stateless, allocation-free and immutable for the lifetime of a routing context.
struct SearchPreparation {
    std::size_t focus{noSearchFocus};
    bool batch{};
};
using SearchPolicy = SearchPreparation (*)(std::size_t source) noexcept;

SearchPreparation reverseLpaPreparation(std::size_t source) noexcept;
SearchPreparation dStarLitePreparation(std::size_t source) noexcept;
SearchPreparation batchBellmanFordPreparation(std::size_t source) noexcept;

// Unknown public identities have no policy and are rejected before allocation.
SearchPolicy searchPolicy(IncrementalAlgorithm algorithm) noexcept;
} // namespace beyond_the_stars::incremental_detail
