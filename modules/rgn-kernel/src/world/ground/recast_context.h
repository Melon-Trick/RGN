// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/support/work_budget.h>
#include "../../support/quota_resource.h"
#include <cstddef>
#include <memory_resource>

namespace rgn::ground_detail {
enum class BackendStop {
    workLimit,
    reentrant,
    unowned,
    numericRange,
    invalidTopology
};
// Allocation owner for one private backend operation/result. Recast objects
// must die first. Remaining raw blocks from exceptional paths are reclaimed
// here; this subset owns no external handles in those blocks. Cleanup never
// consumes work. Upstream resource/budget outlive this owner; access is
// owner-thread or externally serialized, never concurrent on the same owner.
class RecastMemory {
public:
    RecastMemory(std::size_t maximumBytes, WorkBudget& work, std::pmr::memory_resource& upstream)
        : resource_(maximumBytes, upstream), work_(work) {}
    RecastMemory(const RecastMemory&) = delete;
    RecastMemory& operator=(const RecastMemory&) = delete;
    ~RecastMemory();
    void* allocate(std::size_t bytes);
    static void release(void* block) noexcept;
    void charge(std::uint64_t credits);
    std::size_t resident() const noexcept {
        return resource_.resident();
    }
    std::size_t peak() const noexcept {
        return resource_.peak();
    }
    bool exhausted() const noexcept {
        return resource_.exhausted();
    }
    bool allocationFailed() const noexcept {
        return resource_.allocationFailed();
    }

private:
    struct alignas(std::max_align_t) Block {
        RecastMemory* owner;
        Block* previous;
        Block* next;
        std::size_t bytes;
    };
    rgn::detail::QuotaResource resource_;
    WorkBudget& work_;
    Block* blocks_{};
};
// Explicit composition bridge for legacy functions lacking userdata. A fixed
// private TLS pointer only routes allocations/checkpoints, never publication or
// behavior. No global callback installation or fallback allocator. Nested scopes
// refuse; free uses block provenance, independent of the active scope.
class RecastScope {
public:
    explicit RecastScope(RecastMemory&);
    RecastScope(const RecastScope&) = delete;
    RecastScope& operator=(const RecastScope&) = delete;
    ~RecastScope();
};
void recastCheckpoint();
void* recastAllocate(std::size_t bytes);
} // namespace rgn::ground_detail
