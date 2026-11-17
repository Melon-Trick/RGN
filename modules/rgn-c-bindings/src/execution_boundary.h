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
