#pragma once
#include <cstdint>
#include <limits>
#include <optional>
namespace rgn::framework_detail {
// Exact minimum sum of nonnegative INTEGER variables x_i with every pair
// x_i+x_j >= weight on a complete graph. Empty/singleton graphs cost zero.
// Pure value calculation, no allocation/retained state/host/work. For a weighted
// graph, the caller must certify all pair weights >= weight on this same clique.
// This does not certify that physical costs live on an integer lattice.
// Absent means the exact value cannot be represented as uint64, never noPath.
inline std::optional<std::uint64_t> integralCliqueFloor(std::uint64_t count,
                                                        std::uint64_t weight) noexcept {
    if (count < 2)
        return 0;
    const auto half = weight / 2;
    const auto odd = weight % 2 ? count - 1 : 0;
    constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
    if (half && count > (maximum - odd) / half)
        return std::nullopt;
    return count * half + odd;
}
} // namespace rgn::framework_detail
