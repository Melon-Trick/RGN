// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/condition.h>
#include <rgn/support/quota_resource.h>
#include <rgn/support/shared_resource_allocator.h>
#include <bit>

namespace rgn::mission_detail {
struct LeaveSetup {
    bool& busy;
    ~LeaveSetup() {
        busy = false;
    }
};

inline DecisionStatus allocationStatus(const QuotaResource* resource) noexcept {
    return resource && resource->exhausted() ? DecisionStatus::memoryLimit
                                             : DecisionStatus::allocationFailure;
}

inline bool chargeSort(std::size_t count, WorkBudget& work) noexcept {
    // N records: charge N passes of the logarithmic sorting factor before
    // invoking std::sort. Credits are independent of input ordering.
    const auto passes = std::bit_width(count) + 1;
    if (count > work.limit() / passes)
        return work.consume(work.limit()) && work.consume(1);
    return work.consume(count * passes);
}

template <class Storage>
DecisionStatus allocateSetup(std::size_t bytes,
                             std::pmr::memory_resource& upstream,
                             std::shared_ptr<QuotaResource>& memory,
                             std::shared_ptr<Storage>& data) noexcept {
    try {
        memory = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream), bytes, upstream);
        data = std::allocate_shared<Storage>(SharedResourceAllocator<Storage>(memory), *memory);
        return DecisionStatus::ready;
    } catch (const QuotaResource::LimitExceeded&) {
        return DecisionStatus::memoryLimit;
    } catch (const std::bad_alloc&) {
        return allocationStatus(memory.get());
    } catch (...) {
        return DecisionStatus::callbackFailure;
    }
}
}
