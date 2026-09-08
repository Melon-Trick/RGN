#pragma once

#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/occupancy/occlusion_voxel_set.h>

#include <memory>

namespace beyond_the_stars::detail {
// Sole voxel storage, reserved by the owner before publishing occupancy. Destruction can
// transfer the node itself to Volume without allocating. allocate_shared admits its control
// block too; nodes retain only atomic budget state, never Engine, resource or Volume.
struct DeferredOcclusionRemoval {
    explicit DeferredOcclusionRemoval(const RetainedMemoryBudget* budget)
        : voxels(foundation_detail::SharedBudgetAllocator<Int3>(budget)) {}

    OcclusionVoxelSet voxels;
    std::shared_ptr<DeferredOcclusionRemoval> next;
};
} // namespace beyond_the_stars::detail
