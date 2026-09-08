#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <memory>
#include <unordered_set>

namespace beyond_the_stars::detail {
// Sole voxel storage, reserved by the owner before publishing occupancy. Destruction can
// transfer the node itself to Volume without allocating. It never retains the Volume itself.
struct DeferredOcclusionRemoval {
    std::unordered_set<Int3, Int3Hash> voxels;
    std::unique_ptr<DeferredOcclusionRemoval> next;
};
} // namespace beyond_the_stars::detail
