#pragma once

#include <cstddef>
#include <cstdint>

namespace beyond_the_stars::foundation_detail {

[[nodiscard]] constexpr std::uint64_t mixHash64(
    std::uint64_t value) noexcept {
    value ^= value >> 30U;
    value *= 0xbf58476d1ce4e5b9ULL;
    value ^= value >> 27U;
    value *= 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}

[[nodiscard]] constexpr std::size_t combineHash(
    std::size_t seed, std::size_t value) noexcept {
    constexpr std::size_t goldenRatio = 0x9e3779b97f4a7c15ULL;
    return seed ^ (value + goldenRatio + (seed << 6U) + (seed >> 2U));
}

} // namespace beyond_the_stars::foundation_detail
