#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/occupancy/occlusion_voxel_set.h>

#include <memory>

namespace rgn::detail {
// Sole voxel storage, reserved by the owner before publishing occupancy. Destruction can
// transfer the node itself to Volume without allocating. allocate_shared admits its control
// block too; nodes retain only atomic budget state, never Engine, resource or Volume.
struct DeferredOcclusionRemoval {
    explicit DeferredOcclusionRemoval(const RetainedMemoryBudget* budget)
        : voxels(foundation_detail::SharedBudgetAllocator<Int3>(budget)) {}

    OcclusionVoxelSet voxels;
    std::shared_ptr<DeferredOcclusionRemoval> next;
};
} // namespace rgn::detail
