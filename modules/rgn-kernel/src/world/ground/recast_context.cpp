// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "recast_context.h"
#include "RecastAlloc.h"
#include <limits>
#include <new>

namespace rgn::ground_detail {
namespace {
thread_local RecastMemory* active{};
}
RecastScope::RecastScope(RecastMemory& memory) {
    if (active)
        throw BackendStop::reentrant;
    active = &memory;
}
RecastScope::~RecastScope() {
    active = nullptr;
}
void RecastMemory::charge(std::uint64_t credits) {
    if (!work_.consume(credits))
        throw BackendStop::workLimit;
}
void recastCheckpoint() {
    if (!active)
        throw BackendStop::unowned;
    active->charge(1);
}
void* recastAllocate(std::size_t bytes) {
    if (!active)
        throw BackendStop::unowned;
    return active->allocate(bytes);
}
void* RecastMemory::allocate(std::size_t bytes) {
    if (bytes > std::numeric_limits<std::size_t>::max() - sizeof(Block))
        throw BackendStop::numericRange;
    charge(bytes); // Explicit backend units: requested allocation bytes + loop checks.
    const auto total = bytes + sizeof(Block);
    void* raw = resource_.allocate(total, alignof(Block));
    auto* block = ::new (raw) Block{this, nullptr, blocks_, total};
    if (blocks_)
        blocks_->previous = block;
    blocks_ = block;
    return block + 1;
}
void RecastMemory::release(void* pointer) noexcept {
    if (!pointer)
        return;
    auto* block = static_cast<Block*>(pointer) - 1;
    auto& owner = *block->owner;
    // Intrusive provenance avoids a second allocating lookup structure. For A
    // live blocks, allocate/free bookkeeping is O(1), with O(A) retained headers
    // fully included in the byte quota. Upstream costs and metadata are excluded.
    // No performance gain is asserted without a comparison; attribution remains
    // correct when a different scope is active and work is never refunded.
    if (block->previous)
        block->previous->next = block->next;
    else
        owner.blocks_ = block->next;
    if (block->next)
        block->next->previous = block->previous;
    const auto bytes = block->bytes;
    owner.resource_.deallocate(block, bytes, alignof(Block));
}
RecastMemory::~RecastMemory() {
    // O(A) exceptional reclamation, O(1) auxiliary storage. Only allocations of
    // this owner are visited; no source/world iteration, callbacks or work refund.
    // Objects with automatic lifetime already unwound before this owner dies.
    while (blocks_)
        release(blocks_ + 1);
}
} // namespace rgn::ground_detail
namespace rgn::ground_backend {
void* rcAlloc(std::size_t bytes, rcAllocHint) {
    return ground_detail::recastAllocate(bytes);
}
void rcFree(void* pointer) {
    ground_detail::RecastMemory::release(pointer);
}
} // namespace rgn::ground_backend
