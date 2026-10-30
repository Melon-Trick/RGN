#pragma once
#include <cstddef>
#include <memory>

namespace rgn {
class RetainedMemoryBudget;
}

namespace rgn::ground::detail {
/// Query-local cumulative kernel work, including refused proposal legs. The
/// public maximumExpandedNodes is never reset between the original search and
/// refinement. Corridor length/Path::expandedNodes is not an expansion counter.
struct QueryWork {
    std::size_t remaining;
    /// Pin the effective admission owner before any host policy/reclaimer call.
    std::shared_ptr<RetainedMemoryBudget> memory;
    bool consume(unsigned int expanded) noexcept {
        if (expanded > remaining)
            return false;
        remaining -= expanded;
        return true;
    }
};
} // namespace rgn::ground::detail
