// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include <algorithm>
#include <array>

using namespace rgn;
using namespace rgn_java;

namespace {
using rgn_java::valid;
using rgn_java::wire;

constexpr std::array executionPhases{ExecutionPhase::ready,
                                     ExecutionPhase::active,
                                     ExecutionPhase::awaitingReceipt,
                                     ExecutionPhase::needsInterruption,
                                     ExecutionPhase::completed,
                                     ExecutionPhase::interrupted,
                                     ExecutionPhase::failed};
constexpr std::array authorities{
    ExecutionAuthority::notOwned, ExecutionAuthority::owned, ExecutionAuthority::unknown};
constexpr std::array commandKinds{MovementCommandKind::begin,
                                  MovementCommandKind::advance,
                                  MovementCommandKind::interrupt,
                                  MovementCommandKind::transition};
constexpr std::array dispositions{ExecutionReceiptStatus::applied,
                                  ExecutionReceiptStatus::declined,
                                  ExecutionReceiptStatus::unknown};
constexpr std::array issues{ExecutionIssue::none,
                            ExecutionIssue::invalidSettings,
                            ExecutionIssue::invalidInput,
                            ExecutionIssue::staleObservation,
                            ExecutionIssue::deviation,
                            ExecutionIssue::ownership,
                            ExecutionIssue::outcomeUnknown,
                            ExecutionIssue::invalidReceipt,
                            ExecutionIssue::movementFailure,
                            ExecutionIssue::declined};
constexpr std::array events{ExecutionEvent::none,
                            ExecutionEvent::commandReady,
                            ExecutionEvent::awaitingReceipt,
                            ExecutionEvent::began,
                            ExecutionEvent::advanced,
                            ExecutionEvent::completed,
                            ExecutionEvent::interruptionRequested,
                            ExecutionEvent::interrupted,
                            ExecutionEvent::declined,
                            ExecutionEvent::failed,
                            ExecutionEvent::ignored};

uint32_t code(auto value, const auto& values) noexcept {
    return static_cast<uint32_t>(std::ranges::find(values, value) - values.begin());
}
bool valid(const RgnObservation& value) noexcept {
    return value.hasOwner <= 1 && value.reserved == 0 && valid(value.state);
}
MovementObservation observation(const RgnObservation& value) noexcept {
    return {{value.body},
            revision(value.source),
            value.version,
            value.time,
            state(value.state),
            value.hasOwner ? std::optional{revision(value.owner)} : std::nullopt};
}
RgnRevision wire(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}
RgnObservation wire(const MovementObservation& value) noexcept {
    return {wire(value.source),
            value.owner ? wire(*value.owner) : RgnRevision{},
            wire(value.state),
            value.body.value,
            value.version,
            value.time,
            value.owner ? 1U : 0U,
            0};
}
RgnExecutionCommand wire(const MovementCommand& value) noexcept {
    return {wire(value.before()),
            wire(value.candidate()),
            wire(value.execution()),
            value.sequence(),
            value.begin(),
            value.end(),
            code(value.kind(), commandKinds),
            value.phaseFinal() ? 1U : 0U,
            value.releasesAtPhaseEnd() ? 1U : 0U,
            0};
}
RgnReferenceSample wire(const MovementSample& value) noexcept {
    return {wire(value.position), wire(value.velocity), wire(value.acceleration), value.hostState};
}
std::optional<MovementStatus> receiptMovement(RgnStatus status) noexcept {
    switch (status) {
        case rgnReady:
            return MovementStatus::ready;
        case rgnRefused:
            return MovementStatus::refused;
        case rgnUnsupported:
            return MovementStatus::unsupported;
        case rgnInvalid:
            return MovementStatus::invalidInput;
        case rgnStale:
            return MovementStatus::stale;
        case rgnWorkLimit:
            return MovementStatus::workLimit;
        case rgnMemoryLimit:
            return MovementStatus::memoryLimit;
        case rgnAllocationFailure:
            return MovementStatus::allocationFailure;
        case rgnCallbackFailure:
            return MovementStatus::callbackFailure;
        case rgnNumericRange:
            return MovementStatus::numericRange;
        case rgnMissingData:
            return MovementStatus::missingData;
        default:
            return {};
    }
}
void executionReport(RgnExecutionReport& output,
                     const MovementExecution& execution,
                     ExecutionUpdate update) noexcept {
    const auto& current = update.report;
    const auto arrival = execution.arrival();
    output = {arrival ? wire(*arrival) : RgnObservation{},
              current.work,
              current.movementIndex,
              execution.pending() ? execution.pending()->sequence() : 0,
              current.elapsed,
              current.movementElapsed,
              code(update.event, events),
              code(current.phase, executionPhases),
              code(current.authority, authorities),
              code(current.problem.issue, issues),
              wire(current.problem.movement),
              current.interruptionRequested ? 1U : 0U,
              arrival ? 1U : 0U,
              0};
}
} // namespace

RgnStatus
rgnExecutionAdmit(RgnPlan* plan, const RgnRevision* execution, RgnExecutionReport* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!execution || !output || plan->execution)
        return rgnInvalid;
    const CallGuard call;
    try {
        if (plan->declared) {
            if (!revision(*execution).identity || !revision(*execution).revision)
                return rgnRefused;
            plan->execution.emplace(std::move(plan->declared),
                                    plan->world,
                                    nullptr,
                                    plan->executionSettings,
                                    plan->checks,
                                    revision(*execution),
                                    plan->work,
                                    *std::pmr::new_delete_resource());
        } else if (!plan->plan || !plan->plan->execution(plan->execution, revision(*execution))) {
            return rgnRefused;
        }
        executionReport(
            *output, *plan->execution, {ExecutionEvent::none, plan->execution->report()});
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
RgnStatus rgnExecutionPropose(RgnPlan* plan,
                              const RgnObservation* observed,
                              double step,
                              RgnExecutionCommand* command,
                              RgnExecutionReport* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!plan->execution || !observed || !valid(*observed) || !command || !output)
        return rgnInvalid;
    const CallGuard call;
    *command = {};
    try {
        const auto result = plan->execution->propose(observation(*observed), step);
        if (result.command)
            *command = wire(*result.command);
        executionReport(*output, *plan->execution, result.update);
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
RgnStatus rgnExecutionAcknowledge(RgnPlan* plan,
                                  const RgnExecutionReceipt* receipt,
                                  RgnExecutionReport* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!plan->execution || !receipt || !output || receipt->hasObservation > 1
        || (receipt->hasObservation && !valid(receipt->observation))
        || receipt->issue >= issues.size() || receipt->disposition >= dispositions.size())
        return rgnInvalid;
    const auto movement = receiptMovement(receipt->movement);
    if (!movement)
        return rgnInvalid;
    const CallGuard call;
    try {
        const auto update = plan->execution->acknowledge(
            {revision(receipt->execution),
             receipt->sequence,
             dispositions[receipt->disposition],
             {issues[receipt->issue], *movement},
             receipt->hasObservation ? std::optional{observation(receipt->observation)}
                                     : std::nullopt});
        executionReport(*output, *plan->execution, update);
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
RgnStatus rgnExecutionInterrupt(RgnPlan* plan, RgnExecutionReport* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!plan->execution || !output)
        return rgnInvalid;
    const CallGuard call;
    executionReport(*output, *plan->execution, plan->execution->requestInterruption());
    return rgnReady;
}
RgnStatus rgnExecutionSample(RgnPlan* plan,
                             uint64_t sequence,
                             const RgnRevision* currentSource,
                             uint64_t maximumWork,
                             RgnExecutionSamples* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!plan->execution || !currentSource || !output)
        return rgnInvalid;
    *output = {};
    const auto& pending = plan->execution->pending();
    if (!pending || pending->sequence() != sequence
        || pending->kind() != MovementCommandKind::advance)
        return rgnAbsent;
    if (revision(*currentSource) != pending->candidate().sourceRevision())
        return rgnStale;
    const CallGuard call;
    WorkBudget work(maximumWork);
    const auto bytes = plan->executionSettings.maximumSamplingBytes;
    auto& memory = *std::pmr::new_delete_resource();
    const auto sample = [&](double time) {
        return sampleMovement(
            *pending->model(), pending->candidate(), time, plan->world, bytes, work, memory);
    };
    const auto begin = sample(pending->begin());
    if (begin.status != MovementStatus::ready) {
        output->work = work.used();
        return wire(begin.status);
    }
    const auto end = sample(pending->end());
    output->work = work.used();
    if (end.status != MovementStatus::ready)
        return wire(end.status);
    output->begin = wire(begin.sample);
    output->end = wire(end.sample);
    return rgnReady;
}
