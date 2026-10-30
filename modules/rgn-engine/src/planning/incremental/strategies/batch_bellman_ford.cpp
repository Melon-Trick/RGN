#include <rgn/planning/incremental/frontier_key.h>
#include <rgn/planning/incremental/search_policy.h>

#include <cstddef>

namespace rgn::incremental_detail {
SearchPreparation batchBellmanFordPreparation(std::size_t) noexcept {
    // Batch relaxation starts at the goal and ignores per-query source heuristics.
    // CPU/Vulkan implementation selection remains in the compute backend catalog.
    return {noSearchFocus, true};
}
} // namespace rgn::incremental_detail
