// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "wire.h"
#include "../execution_proposal.h"
#include "../host_movement.h"
#include "../plan.h"
#include <rgn/support/quota_resource.h>
#include <limits>

struct RgnMovementEngagement {
    const std::thread::id owner = std::this_thread::get_id();
    rgn::MovementEngagement value;
};

namespace {
using namespace rgn;
using namespace rgn_java;

RgnStatus accessEngagement(const RgnMovementEngagement* owner) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!owner)
        return rgnInvalid;
    return owner->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
RgnEngagementInfo info(const RgnMovementEngagement& owner) noexcept {
    return {wireObservation(owner.value.observation()),
            owner.value.receiptSequence(),
            owner.value.remaining(),
            sizeof(owner)};
}
}

extern "C" RgnStatus rgnExecutionEngagementCapture(RgnPlan* plan,
                                                   uint64_t maximumBytes,
                                                   RgnMovementEngagement** output,
                                                   RgnEngagementInfo* report) {
    if (output)
        *output = nullptr;
    if (report)
        *report = {};
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!output || !report)
        return rgnInvalid;
    const CallGuard call;
    try {
        auto value = executionEngagement(*plan);
        if (!value)
            return rgnAbsent;
        if (maximumBytes < sizeof(RgnMovementEngagement))
            return rgnMemoryLimit;
        // One fixed-size snapshot and one shared model reference: O(1) capture
        // time/retained payload, excluding allocation and model-owned storage.
        // No plan, graph, geometry or execution grant is copied/retained here.
        auto owner = std::make_unique<RgnMovementEngagement>(
            RgnMovementEngagement{std::this_thread::get_id(), std::move(*value)});
        *report = info(*owner);
        *output = owner.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

extern "C" RgnStatus rgnEngagementInspect(const RgnMovementEngagement* owner,
                                          RgnEngagementInfo* output) {
    if (output)
        *output = {};
    if (const auto status = accessEngagement(owner); status != rgnReady)
        return status;
    if (!output)
        return rgnInvalid;
    const CallGuard call;
    *output = info(*owner);
    return rgnReady;
}

extern "C" RgnStatus rgnEngagementBorrowCallbacks(const RgnMovementEngagement* owner) {
    if (const auto status = accessEngagement(owner); status != rgnReady)
        return status;
    const CallGuard call;
    return borrowHostMovementCallbacks(owner->value.model());
}

extern "C" RgnStatus rgnEngagementBounds(RgnMovementEngagement* owner,
                                         double begin,
                                         double end,
                                         uint64_t maximumWork,
                                         uint64_t maximumBytes,
                                         RgnEngagementBoundsReport* output) {
    if (output)
        *output = {};
    if (const auto status = accessEngagement(owner); status != rgnReady)
        return status;
    if (!output || maximumBytes > std::numeric_limits<std::size_t>::max())
        return rgnInvalid;
    const CallGuard call;
    WorkBudget work(maximumWork);
    QuotaResource memory(static_cast<std::size_t>(maximumBytes), *std::pmr::new_delete_resource());
    std::pmr::monotonic_buffer_resource scratch(&memory);
    WorkContext context{work, scratch};
    MovementBoundsResult result{MovementStatus::callbackFailure, {}};
    try {
        result = owner->value.bounds(begin, end, context);
    } catch (const QuotaResource::LimitExceeded&) {
        result.status = MovementStatus::memoryLimit;
    } catch (const std::bad_alloc&) {
        result.status = MovementStatus::allocationFailure;
    } catch (...) {
        result.status = MovementStatus::callbackFailure;
    }
    // The kernel catches model exceptions too. Preserve a local quota refusal
    // even when it returned allocationFailure or an untrusted model ignored it.
    // Work and peak accounting are O(1); model/host query costs are separate.
    if (work.exhausted())
        result.status = MovementStatus::workLimit;
    else if (memory.exhausted())
        result.status = MovementStatus::memoryLimit;
    else if (memory.allocationFailed())
        result.status = MovementStatus::allocationFailure;
    if (result.status == MovementStatus::ready && !result.bounds)
        result.status = MovementStatus::invalidInput;
    output->work = work.used();
    output->peakBytes = memory.peak();
    output->detail = movement_wire::detail(result.status);
    if (result.status == MovementStatus::ready) {
        output->hasBounds = 1;
        output->bounds = {wire(result.bounds->minimum()), wire(result.bounds->maximum())};
    }
    return wire(result.status);
}

extern "C" RgnStatus rgnEngagementDestroy(RgnMovementEngagement* owner) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!owner)
        return rgnReady;
    if (const auto status = accessEngagement(owner); status != rgnReady)
        return status;
    const CallGuard call;
    delete owner;
    return rgnReady;
}
