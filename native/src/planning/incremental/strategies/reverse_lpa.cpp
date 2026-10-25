#include <rgn/planning/incremental/frontier_key.h>
#include <rgn/planning/incremental/search_policy.h>

#include <cstddef>

namespace rgn::incremental_detail {
SearchPreparation reverseLpaPreparation(std::size_t) noexcept {
    // Zero heuristic preserves solved costs for requests sharing a destination.
    return {noSearchFocus, false};
}
} // namespace rgn::incremental_detail
