#pragma once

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

} // namespace beyond_the_stars::foundation_detail
