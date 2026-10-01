#pragma once
#include <array>
#include <cstddef>

namespace beyond_the_stars::moving_formation_detail {
// Conservative world-space bounds of one linearly swept reservation sphere.
// Scratch belongs to Work's memory ledger and is reused across certified ticks.
struct FormationSweepBounds {
    std::array<double, 3> low{}, high{};
    std::size_t member{};
};
} // namespace beyond_the_stars::moving_formation_detail
