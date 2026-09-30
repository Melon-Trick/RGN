#pragma once

#include <cstdint>
#include <limits>

namespace beyond_the_stars::foundation_detail {

/// Invalidate one issued generation. Zero is the permanently retired state: neither saturation
/// nor repeated retirement may wrap to an earlier identity. Returns whether reuse remains legal.
/// Slot owners must exclude retired entries from their free-list/search and never reset them.
[[nodiscard]] constexpr bool retireSlotGeneration(std::uint32_t& generation) noexcept {
    if (generation == 0)
        return false;
    generation = generation == std::numeric_limits<std::uint32_t>::max() ? 0 : generation + 1;
    return generation != 0;
}

} // namespace beyond_the_stars::foundation_detail
