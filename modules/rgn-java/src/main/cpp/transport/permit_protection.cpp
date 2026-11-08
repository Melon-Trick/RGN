// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "execution_proposal.h"
#include "plan.h"
#include <rgn/navigation/coordination_permit.h>
#include <new>

struct RgnPermitProtection {
    explicit RgnPermitProtection(uint64_t identity) noexcept : registration(identity) {}

    const std::thread::id owner{std::this_thread::get_id()};
    rgn::CoordinationPermitRegistration registration;
};

namespace {
using namespace rgn;
using namespace rgn_java;

RgnStatus protectionAccess(const RgnPermitProtection* protection) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!protection)
        return rgnInvalid;
    return protection->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}

uint32_t permitState(CoordinationPermitState state) noexcept {
    using enum CoordinationPermitState;
    switch (state) {
        case idle:
            return rgnPermitIdle;
        case offered:
            return rgnPermitOffered;
        case committed:
            return rgnPermitCommitted;
        case retiring:
            return rgnPermitRetiring;
    }
    return rgnPermitIdle;
}

void readProtection(const RgnPermitProtection& protection,
                    RgnPermitProtectionReport& report,
                    uint64_t work) noexcept {
    const auto deadline = protection.registration.protectedUntil();
    report = {deadline.value_or(0),
              work,
              permitState(protection.registration.state()),
              deadline ? 1U : 0U};
}

// The borrowed command is read on its owner thread without invoking host
// callbacks. Selecting the effect and updating the fixed registration use
// O(1) time and stack space, with no copy or retained owner handle.
RgnStatus findEffect(RgnPlan* plan,
                     const RgnPermitEffectKey* effect,
                     const MovementCommand*& command) noexcept {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!effect || !effect->execution.identity || !effect->execution.revision || !effect->sequence)
        return rgnInvalid;
    command = pendingExecution(*plan);
    if (!command)
        return rgnAbsent;
    return command->execution() == revision(effect->execution)
                   && command->sequence() == effect->sequence
               ? rgnReady
               : rgnStale;
}

template <class Action>
RgnStatus updateProtection(RgnPermitProtection* protection,
                           RgnPermitProtectionReport* output,
                           Action action) noexcept {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = protectionAccess(protection); status != rgnReady)
        return status;
    uint64_t work{};
    const auto status = action(protection->registration, work);
    readProtection(*protection, *output, work);
    return status;
}
} // namespace

RgnStatus
rgnPermitProtectionCreate(uint64_t identity, uint64_t maximumBytes, RgnPermitProtection** handle) {
    if (!handle)
        return rgnInvalid;
    *handle = nullptr;
    if (CallGuard::busy())
        return rgnReentrant;
    if (!identity)
        return rgnInvalid;
    if (maximumBytes < sizeof(RgnPermitProtection))
        return rgnMemoryLimit;
    *handle = new (std::nothrow) RgnPermitProtection(identity);
    return *handle ? rgnReady : rgnAllocationFailure;
}

RgnStatus rgnPermitProtectionDestroy(RgnPermitProtection* protection) {
    if (const auto status = protectionAccess(protection); status != rgnReady)
        return status;
    if (protection->registration.protectedUntil())
        return rgnAuthorityUnresolved;
    if (protection->registration.state() != CoordinationPermitState::idle)
        return rgnRefused;
    delete protection;
    return rgnReady;
}

RgnStatus rgnPermitProtectionRead(const RgnPermitProtection* protection,
                                  RgnPermitProtectionReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = protectionAccess(protection); status != rgnReady)
        return status;
    readProtection(*protection, *output, 0);
    return rgnReady;
}

RgnStatus rgnPermitProtectionOffer(RgnPermitProtection* protection,
                                   const RgnPhasePermitInput* permit,
                                   const RgnObservation* before,
                                   RgnPermitProtectionReport* output) {
    return updateProtection(protection, output, [&](auto& registration, uint64_t&) {
        if (!permit || !before || !valid(*before) || !permit->population.identity
            || !permit->population.revision || !permit->frame.identity || !permit->frame.revision)
            return RgnStatus{rgnInvalid};
        const MovementPhasePermit offered{revision(permit->revision),
                                          revision(permit->population),
                                          revision(permit->frame),
                                          {permit->body},
                                          permit->observationVersion,
                                          permit->sampledAt,
                                          permit->duration,
                                          {}};
        return wire(registration.offer(offered, observation(*before)));
    });
}

RgnStatus rgnPermitProtectionRevoke(RgnPermitProtection* protection,
                                    const RgnRevision* permit,
                                    RgnPermitProtectionReport* output) {
    return updateProtection(protection, output, [&](auto& registration, uint64_t&) {
        return permit ? wire(registration.revoke(revision(*permit))) : rgnInvalid;
    });
}

RgnStatus rgnPermitProtectionCommit(RgnPermitProtection* protection,
                                    RgnPlan* plan,
                                    const RgnPermitEffectKey* effect,
                                    const RgnObservation* before,
                                    uint64_t maximumWork,
                                    RgnPermitProtectionReport* output) {
    return updateProtection(protection, output, [&](auto& registration, uint64_t& spent) {
        const MovementCommand* command{};
        if (const auto status = findEffect(plan, effect, command); status != rgnReady)
            return status;
        if (!before || !valid(*before))
            return RgnStatus{rgnInvalid};
        WorkBudget work(maximumWork);
        const auto status = registration.commit(*command, observation(*before), work);
        spent = work.used();
        return wire(status);
    });
}

RgnStatus rgnPermitProtectionComplete(RgnPermitProtection* protection,
                                      RgnPlan* plan,
                                      const RgnPermitEffectKey* effect,
                                      const RgnObservation* endpoint,
                                      double positionTolerance,
                                      double velocityTolerance,
                                      RgnPermitProtectionReport* output) {
    return updateProtection(protection, output, [&](auto& registration, uint64_t&) {
        const MovementCommand* command{};
        if (const auto status = findEffect(plan, effect, command); status != rgnReady)
            return status;
        if (!endpoint || !valid(*endpoint))
            return RgnStatus{rgnInvalid};
        if (command->kind() != MovementCommandKind::advance || !command->phaseFinal()
            || endpoint->version <= command->before().version
            || endpoint->time < command->before().time)
            return RgnStatus{rgnRefused};
        return registration.complete(
                   *command, observation(*endpoint), positionTolerance, velocityTolerance)
                   ? RgnStatus{rgnReady}
                   : RgnStatus{rgnRefused};
    });
}

RgnStatus rgnPermitProtectionCompleteVerifiedStop(RgnPermitProtection* protection,
                                                  RgnPlan* plan,
                                                  const RgnExecutionReceipt* receipt,
                                                  const RgnRevision* coordination,
                                                  RgnPermitProtectionReport* output) {
    return updateProtection(protection, output, [&](auto& registration, uint64_t&) {
        const auto received = decodeExecutionReceipt(receipt, coordination);
        if (!received)
            return RgnStatus{rgnInvalid};
        const RgnPermitEffectKey effect{receipt->execution, receipt->sequence};
        const MovementCommand* command{};
        if (const auto status = findEffect(plan, &effect, command); status != rgnReady)
            return status;
        return registration.completeInterruption(*command, *received) ? RgnStatus{rgnReady}
                                                                      : RgnStatus{rgnRefused};
    });
}
