#include <beyond_the_stars/planning/incremental/search_policy.h>

#include <cstddef>

namespace beyond_the_stars::incremental_detail {
SearchPreparation reverseLpaPreparation(std::size_t) noexcept {
    // Zero heuristic preserves solved costs for requests sharing a destination.
    return {noSearchFocus, false};
}
} // namespace beyond_the_stars::incremental_detail
