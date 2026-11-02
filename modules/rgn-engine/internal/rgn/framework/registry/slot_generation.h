#pragma once

#include <concepts>
#include <limits>

namespace rgn::foundation_detail {

/// Invalidate one issued generation. Zero is the permanently retired state: neither saturation
/// nor repeated retirement may wrap to an earlier identity. Returns whether reuse remains legal.
/// Slot owners must exclude retired entries from their free-list/search and never reset them.
template <std::unsigned_integral Generation>
    requires(!std::same_as<Generation, bool>)
[[nodiscard]] constexpr bool retireSlotGeneration(Generation& generation) noexcept {
    if (generation == 0)
        return false;
    generation = generation == std::numeric_limits<Generation>::max() ? 0 : generation + 1;
    return generation != 0;
}

} // namespace rgn::foundation_detail
