// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "callback_scope.h"
#include "execution_codec.h"
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <thread>

namespace rgn_c {
template <class Owner>
RgnExecutionStatus access(const Owner* owner) noexcept {
    if (CallbackScope::active())
        return rgnExecutionReentrant;
    if (!owner)
        return rgnExecutionInvalid;
    return owner->owner == std::this_thread::get_id() ? rgnExecutionOk : rgnExecutionWrongThread;
}

template <class Action>
RgnExecutionStatus call(Action action) noexcept {
    try {
        return action();
    } catch (const std::invalid_argument&) {
        return rgnExecutionInvalid;
    } catch (...) {
        return rgnExecutionFailed;
    }
}

template <class Owner>
RgnExecutionStatus release(Owner* owner) noexcept {
    if (CallbackScope::active())
        return rgnExecutionReentrant;
    if (!owner)
        return rgnExecutionOk;
    if (const auto status = access(owner); status != rgnExecutionOk)
        return status;
    delete owner;
    return rgnExecutionOk;
}

inline RgnExecutionProposal encodeProposal(const rgn::ExecutionProposal& value) noexcept {
    return {execution::encode(value.update),
            value.command.has_value(),
            value.command ? execution::encode(*value.command) : RgnExecutionMovementCommand{}};
}

inline RgnExecutionStatus engagementBounds(const std::optional<rgn::MovementEngagement>& current,
                                           const RgnExecutionMovementEngagement* expected,
                                           double begin,
                                           double end,
                                           std::uint64_t credits,
                                           std::size_t bytes,
                                           RgnExecutionEngagementBounds* output) noexcept {
    if (!expected || !output)
        return rgnExecutionInvalid;
    if (!current || current->receiptSequence() != expected->receiptSequence)
        return rgnExecutionAbsent;
    const auto& applied = current->observation();
    const auto& stamp = expected->observation;
    if (!applied.owner || !stamp.owner.present
        || *applied.owner != execution::decodeExecutionSourceRevision(stamp.owner.value)
        || applied.source != execution::decodeExecutionSourceRevision(stamp.source)
        || applied.version != stamp.version || applied.body.value != stamp.body.value
        || applied.time != stamp.time)
        return rgnExecutionAbsent;

    // The live view and stamp check take O(1) time and storage. Only the model
    // query uses variable work/scratch, charged to this call; the host's own
    // allocations and the execution's grant are outside these counters.
    return call([&] {
        rgn::WorkBudget work(credits);
        rgn::QuotaResource memory(bytes, *std::pmr::new_delete_resource());
        std::pmr::monotonic_buffer_resource scratch(&memory);
        rgn::WorkContext context{work, scratch};
        const auto result = current->bounds(begin, end, context);
        auto status = result.status;
        if (work.exhausted())
            status = rgn::MovementStatus::workLimit;
        else if (memory.exhausted())
            status = rgn::MovementStatus::memoryLimit;
        else if (memory.allocationFailed())
            status = rgn::MovementStatus::allocationFailure;
        const bool present = status == rgn::MovementStatus::ready && result.bounds.has_value();
        *output = {{execution::encode(status),
                    present,
                    present ? execution::encode(*result.bounds) : RgnExecutionAabb{}},
                   work.used(),
                   memory.peak()};
        return rgnExecutionOk;
    });
}

inline RgnExecutionStatus samplePending(const rgn::MovementCommand* pending,
                                        rgn::MovementWorld& world,
                                        std::uint64_t sequence,
                                        double elapsed,
                                        std::uint64_t credits,
                                        std::size_t bytes,
                                        RgnExecutionMovementSampling* output) noexcept {
    if (!output)
        return rgnExecutionInvalid;
    if (!pending || pending->sequence() != sequence
        || pending->kind() != rgn::MovementCommandKind::advance)
        return rgnExecutionAbsent;
    if (!std::isfinite(elapsed) || elapsed < pending->begin() || elapsed > pending->end())
        return rgnExecutionInvalid;
    return call([&]() -> RgnExecutionStatus {
        rgn::WorkBudget work(credits);
        rgn::QuotaResource memory(bytes, *std::pmr::new_delete_resource());
        *output = execution::encode(rgn::sampleMovement(
            *pending->model(), pending->candidate(), elapsed, world, bytes, work, memory));
        return rgnExecutionOk;
    });
}
} // namespace rgn_c
