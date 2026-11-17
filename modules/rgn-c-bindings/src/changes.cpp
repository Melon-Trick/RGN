// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "changes_codec.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <limits>
#include <new>
#include <vector>

struct RgnChangeHandle {
    rgn::SearchChangeSet value;
};

uint64_t rgnChangeAbiFingerprint() {
    return rgnChangeAbiFingerprintValue;
}

size_t rgnChangeHandleBytes() {
    return sizeof(RgnChangeHandle);
}

RgnChangeCreated rgnChangeCreate(RgnChangeRevision from,
                                 RgnChangeRevision to,
                                 const uint64_t* ids,
                                 size_t count,
                                 RgnChangeLimits limits,
                                 size_t inputBytes,
                                 size_t maximumHandleBytes,
                                 uint64_t credits) {
    if (maximumHandleBytes < sizeof(RgnChangeHandle))
        return {rgnChangeBuildMemoryLimit, nullptr};
    if ((!ids && count) || count > limits.maximumInputStates)
        return {rgnChangeBuildStateLimit, nullptr};
    rgn::WorkBudget work(credits);
    rgn::QuotaResource memory(inputBytes, *std::pmr::new_delete_resource());
    try {
        if (!work.consume(count))
            return {rgnChangeBuildWorkLimit, nullptr};
        if (count > inputBytes / sizeof(rgn::SearchState))
            return {rgnChangeBuildMemoryLimit, nullptr};
        // Adapt K caller IDs as K kernel values in O(K) time and capped temporary
        // bytes. Kernel construction charges sorting, deduplication and storage.
        std::pmr::vector<rgn::SearchState> input(&memory);
        if (count > input.max_size())
            return {rgnChangeBuildStateLimit, nullptr};
        input.reserve(count);
        for (std::size_t index = 0; index < count; ++index)
            input.push_back({ids[index]});
        auto result =
            rgn::SearchChangeSetBuilder{}.states(input).build(rgn_c::changes::decode(from),
                                                              rgn_c::changes::decode(to),
                                                              rgn_c::changes::decode(limits),
                                                              work,
                                                              *std::pmr::new_delete_resource());
        if (!result.changes)
            return {rgn_c::changes::encode(result.status), nullptr};
        return {rgnChangeBuildReady, new RgnChangeHandle{std::move(*result.changes)}};
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return {rgnChangeBuildMemoryLimit, nullptr};
    } catch (const std::bad_alloc&) {
        return {rgnChangeBuildAllocationFailure, nullptr};
    } catch (...) {
        return {rgnChangeBuildResourceFailure, nullptr};
    }
}

RgnChangeHandle* rgnChangeShare(const RgnChangeHandle* handle, size_t maximumHandleBytes) {
    if (maximumHandleBytes < sizeof(RgnChangeHandle))
        return nullptr;
    // O(1) sharing time and one handle of extra retained space. The directory
    // already belongs to the native batch. Allocator and refcount costs are extra.
    return new (std::nothrow) RgnChangeHandle{handle->value};
}

void rgnChangeRelease(RgnChangeHandle* handle) {
    delete handle;
}

RgnChangeInfo rgnChangeInspect(const RgnChangeHandle* handle) {
    const auto& value = handle->value;
    return {rgn_c::changes::encode(value.from()),
            rgn_c::changes::encode(value.to()),
            rgn_c::changes::encode(value.statistics())};
}

RgnChangeRead rgnChangeRead(const RgnChangeHandle* handle,
                            RgnChangeIndex begin,
                            RgnChangeCount count,
                            uint64_t credits,
                            uint64_t* output,
                            size_t capacity) {
    constexpr auto maximumElements = std::numeric_limits<std::size_t>::max() / sizeof(uint64_t);
    rgn::WorkBudget work(credits);
    const auto page = rgn::readSearchChangePage(
        handle->value, begin, count, work, std::min(capacity, maximumElements) * sizeof(uint64_t));
    // O(K) copy for K selected IDs after one native reservation. No temporary
    // output allocation. On refusal the native span is empty.
    for (std::size_t index = 0; index < page.states.size(); ++index)
        output[index] = page.states[index].value;
    return {rgn_c::changes::encode(page.status), page.work, page.states.size()};
}
