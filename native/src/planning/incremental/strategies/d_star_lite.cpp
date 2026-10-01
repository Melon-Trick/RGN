#include <beyond_the_stars/planning/incremental/search_policy.h>

#include <cstddef>

namespace beyond_the_stars::incremental_detail {
SearchPreparation dStarLitePreparation(std::size_t source) noexcept {
    // The repair kernel retains its lazy key offset when this source moves.
    // A full-field request disables the geometric heuristic in the same kernel.
    return {source, false};
}
} // namespace beyond_the_stars::incremental_detail
