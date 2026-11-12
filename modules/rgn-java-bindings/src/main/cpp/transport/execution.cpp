// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "execution_proposal.h"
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
                                  MovementCommandKind::transition,
                                  MovementCommandKind::retarget};
static_assert(commandKinds[rgnCommandRetarget] == MovementCommandKind::retarget);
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
} // namespace

bool rgn_java::valid(const RgnObservation& value) noexcept {
    return value.hasOwner <= 1 && value.reserved == 0 && valid(value.state);
}
MovementObservation rgn_java::observation(const RgnObservation& value) noexcept {
    return {{value.body},
            revision(value.source),
            value.version,
            value.time,
            state(value.state),
            value.hasOwner ? std::optional{revision(value.owner)} : std::nullopt};
}
namespace {
RgnRevision wire(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}
RgnRevision wire(std::optional<SourceRevision> value) noexcept {
    return value ? wire(*value) : RgnRevision{};
}
std::optional<SourceRevision> optionalRevision(RgnRevision value) noexcept {
    return value.identity ? std::optional{revision(value)} : std::nullopt;
}
bool validOptionalRevision(RgnRevision value) noexcept {
    return bool(value.identity) == bool(value.revision);
}
} // namespace

RgnObservation rgn_java::wireObservation(const MovementObservation& value) noexcept {
    return {::wire(value.source),
            value.owner ? ::wire(*value.owner) : RgnRevision{},
            wire(value.state),
            value.body.value,
            value.version,
            value.time,
            value.owner ? 1U : 0U,
            0};
}
namespace {
RgnExecutionCommand wireCommand(const MovementCommand& value) noexcept {
    return {wireObservation(value.before()),
            wire(value.candidate()),
            wire(value.execution()),
            value.sequence(),
            value.begin(),
            value.end(),
            code(value.kind(), commandKinds),
            value.phaseFinal() ? 1U : 0U,
            value.releasesAtPhaseEnd() ? 1U : 0U,
            0,
            wire(value.regionalRevision()),
            wire(value.regionalContinuation())};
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
NavigationSession* session(const RgnPlan& plan) noexcept {
    return plan.incremental ? plan.incremental->session.get() : nullptr;
}

} // namespace

std::optional<NavigationStop> rgn_java::executionStop(const RgnPlan& plan) noexcept {
    if (const auto* owner = session(plan))
        return owner->stopped();
    return plan.execution ? NavigationStop::capture(*plan.execution) : std::nullopt;
}

const MovementCommand* rgn_java::pendingExecution(const RgnPlan& plan) noexcept {
    if (const auto* current = session(plan))
        return current->pending();
    return plan.execution && plan.execution->pending() ? &*plan.execution->pending() : nullptr;
}

std::optional<ExecutionReport> rgn_java::executionState(const RgnPlan& plan) noexcept {
    if (const auto* owner = session(plan))
        return owner->execution();
    return plan.execution ? std::optional{plan.execution->report()} : std::nullopt;
}

MovementWorld& rgn_java::executionWorld(RgnPlan& plan) noexcept {
    if (plan.incremental)
        return *plan.incremental->live;
    if (auto* steering = plan.steeringWorld())
        return *steering;
    return plan.world();
}

void rgn_java::executionReport(RgnExecutionReport& output,
                               const RgnPlan& plan,
                               ExecutionUpdate update) noexcept {
    const auto& current = update.report;
    const auto* owner = session(plan);
    const auto arrival = owner ? owner->arrival() : plan.execution->arrival();
    const auto* command = pendingExecution(plan);
    output = {arrival ? wireObservation(*arrival) : RgnObservation{},
              current.work,
              current.movementIndex,
              command ? command->sequence() : 0,
              current.elapsed,
              current.movementElapsed,
              code(update.event, events),
              code(current.phase, executionPhases),
              code(current.authority, authorities),
              code(current.problem.issue, issues),
              wire(current.problem.movement),
              current.interruptionRequested ? 1U : 0U,
              arrival ? 1U : 0U,
              0,
              {}};
    if (current.recovery) {
        uint32_t action = rgnRecoveryActionStop;
        switch (current.recovery->action) {
            case RecoveryAction::rejoinPath:
                action = rgnRecoveryRejoinPath;
                break;
            case RecoveryAction::stop:
                break;
            case RecoveryAction::stopThenReplan:
                action = rgnRecoveryStopThenReplan;
                break;
            case RecoveryAction::waitForObservation:
                action = rgnRecoveryActionWaitForObservation;
                break;
        }
        output.recovery = {1, action, current.recovery->stopObserved ? 1U : 0U, 0};
    }
}

RgnStatus rgn_java::writeExecutionProposal(const RgnPlan& plan,
                                           const ExecutionProposal& proposal,
                                           RgnExecutionCommand& command,
                                           RgnExecutionReport& report,
                                           RgnRevision* coordination,
                                           RgnRevision* steeringBoundary) noexcept {
    if (proposal.command) {
        command = wireCommand(*proposal.command);
        if (coordination)
            *coordination = ::wire(proposal.command->coordination());
        if (steeringBoundary)
            *steeringBoundary = ::wire(proposal.command->steeringBoundary());
    }
    executionReport(report, plan, proposal.update);
    return rgnReady;
}

namespace {
RgnStatus wireAdmission(const NavigationAdmission& admission) noexcept {
    switch (admission.status) {
        case NavigationAdmissionStatus::ready:
            return rgnReady;
        case NavigationAdmissionStatus::authorityUnresolved:
            return rgnAuthorityUnresolved;
        case NavigationAdmissionStatus::notReady:
            return rgnRefused;
        case NavigationAdmissionStatus::refused:
            return admission.problem.issue == NavigationIssue::none ? rgnRefused
                                                                    : wire(admission.problem);
    }
    return rgnNativeFailure;
}
} // namespace

RgnStatus
rgnExecutionAdmit(RgnPlan* plan, const RgnRevision* execution, RgnExecutionReport* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!execution || !output || plan->execution)
        return rgnInvalid;
    if (session(*plan))
        return rgnUnsupported;
    const CallGuard call;
    try {
        if (plan->declared) {
            if (!revision(*execution).identity || !revision(*execution).revision)
                return rgnRefused;
            plan->execution.emplace(std::move(plan->declared),
                                    plan->world(),
                                    plan->declaredQueries.get(),
                                    plan->executionSettings,
                                    plan->checks,
                                    revision(*execution),
                                    plan->work,
                                    *std::pmr::new_delete_resource());
        } else if (!plan->plan || !plan->plan->execution(plan->execution, revision(*execution))) {
            return rgnRefused;
        }
        executionReport(*output, *plan, {ExecutionEvent::none, plan->execution->report()});
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

RgnStatus rgnSessionAdmit(RgnPlan* plan,
                          const RgnRevision* execution,
                          uint64_t executionWork,
                          RgnSessionAdmissionReport* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!output)
        return rgnInvalid;
    *output = {};
    auto* owner = session(*plan);
    if (!owner || !execution || !execution->identity || !execution->revision)
        return rgnInvalid;
    const CallGuard call;
    try {
        auto work = std::make_unique<WorkBudget>(executionWork);
        const auto admission = owner->admit(revision(*execution), *work);
        if (admission.committed) {
            plan->incremental->executionWork = std::move(work);
            output->committed = 1;
        }
        if (const auto report = owner->execution()) {
            executionReport(output->execution, *plan, {ExecutionEvent::none, *report});
            output->hasExecution = 1;
        }
        return wireAdmission(admission);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

RgnStatus rgnRegionalExecutionStage(RgnPlan* current,
                                    RgnPlan* successor,
                                    const RgnRevision* permit,
                                    uint64_t maximumRegionalBytes) {
    if (const auto status = access(current); status != rgnReady)
        return status;
    if (const auto status = access(successor); status != rgnReady)
        return status;
    if (current == successor || !permit || !permit->identity || !permit->revision
        || !current->execution || !successor->plan || successor->execution)
        return rgnInvalid;
    const CallGuard call;
    try {
        const auto status = successor->plan->stageRegional(
            *current->execution, revision(*permit), maximumRegionalBytes);
        if (status == MovementStatus::ready)
            successor->plan.reset();
        return wire(status);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

RgnStatus rgnRegionalExecutionResidentBytes(RgnPlan* plan, uint64_t* bytes) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!plan->execution || !bytes)
        return rgnInvalid;
    // O(1) read of at most two window counters. No scan of either local
    // graph and no allocation. Search and transfer scratch are separate.
    *bytes = plan->execution->regionalResidentBytes();
    return rgnReady;
}

RgnStatus rgnRegionalExecutionFrontier(RgnPlan* plan, RgnRegionalExecutionFrontier* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!plan->execution || !output)
        return rgnInvalid;
    *output = {};
    const auto frontier = plan->execution->regionalFrontier();
    if (!frontier)
        return rgnAbsent;
    // O(1) read of the settled frontier and staged permit, without credits.
    *output = {wire(frontier->permit), frontier->recoveryNeeded ? 1U : 0U, 0};
    return rgnReady;
}

RgnStatus rgnRegionalExecutionStopped(RgnPlan* plan, RgnRegionalStopped* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (!plan->execution || !plan->regionalDestination)
        return rgnAbsent;
    const auto stopped = plan->execution->stopped();
    if (!stopped)
        return rgnAbsent;
    *output = {wireObservation(*stopped),
               plan->regionalDestination->topologyIdentity,
               plan->regionalDestination->state};
    return rgnReady;
}

RgnStatus rgnRegionalExecutionProposeContinuation(RgnPlan* plan,
                                                  const RgnObservation* observed,
                                                  const RgnRevision* permit,
                                                  RgnExecutionCommand* command,
                                                  RgnExecutionReport* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!plan->execution || !observed || !valid(*observed) || !permit || !command || !output)
        return rgnInvalid;
    const CallGuard call;
    *command = {};
    try {
        const auto proposal =
            plan->execution->proposeRegionalContinuation(observation(*observed), revision(*permit));
        return writeExecutionProposal(*plan, proposal, *command, *output);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

std::optional<MovementEngagement> rgn_java::executionEngagement(const RgnPlan& plan) noexcept {
    if (const auto* owner = session(plan))
        return owner->engagement();
    return plan.execution ? plan.execution->engagement() : std::nullopt;
}

RgnStatus rgn_java::proposeExecution(RgnPlan* plan,
                                     const RgnObservation* observed,
                                     double step,
                                     const AvoidancePhaseInput* avoidance,
                                     RgnExecutionCommand* command,
                                     RgnExecutionReport* output,
                                     RgnRevision* coordination,
                                     RgnRevision* steeringBoundary) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    const auto owner = session(*plan);
    if ((!owner && !plan->execution) || !observed || !valid(*observed) || !command || !output)
        return rgnInvalid;
    if (plan->steeringBoundaryTransport && !steeringBoundary)
        return rgnUnsupported;
    const CallGuard call;
    *command = {};
    try {
        const auto state = observation(*observed);
        const auto result = owner ? owner->propose(state, step, avoidance)
                                  : std::optional{plan->execution->propose(state, step, avoidance)};
        if (!result)
            return rgnInvalid;
        return writeExecutionProposal(
            *plan, *result, *command, *output, coordination, steeringBoundary);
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
    return proposeExecution(plan, observed, step, nullptr, command, output);
}

RgnStatus rgnExecutionAcknowledge(RgnPlan* plan,
                                  const RgnExecutionReceipt* receipt,
                                  RgnExecutionReport* output) {
    return rgnExecutionAcknowledgeCoordinated(plan, receipt, nullptr, output);
}

std::optional<ExecutionReceipt>
rgn_java::decodeExecutionReceipt(const RgnExecutionReceipt* receipt,
                                 const RgnRevision* coordination,
                                 const RgnRevision* steeringBoundary) noexcept {
    if (!receipt || receipt->hasObservation > 1
        || (receipt->hasObservation && !valid(receipt->observation))
        || (coordination && !validOptionalRevision(*coordination))
        || (steeringBoundary && !validOptionalRevision(*steeringBoundary))
        || !validOptionalRevision(receipt->regionalRevision)
        || !validOptionalRevision(receipt->regionalContinuation) || receipt->issue >= issues.size()
        || receipt->disposition >= dispositions.size())
        return std::nullopt;
    const auto movement = receiptMovement(receipt->movement);
    if (!movement)
        return std::nullopt;
    return ExecutionReceipt{
        revision(receipt->execution),
        receipt->sequence,
        dispositions[receipt->disposition],
        {issues[receipt->issue], *movement},
        receipt->hasObservation ? std::optional{observation(receipt->observation)} : std::nullopt,
        coordination ? optionalRevision(*coordination) : std::nullopt,
        optionalRevision(receipt->regionalRevision),
        optionalRevision(receipt->regionalContinuation),
        steeringBoundary ? optionalRevision(*steeringBoundary) : std::nullopt};
}

RgnStatus rgnExecutionAcknowledgeCoordinated(RgnPlan* plan,
                                             const RgnExecutionReceipt* receipt,
                                             const RgnRevision* coordination,
                                             RgnExecutionReport* output) {
    return rgnExecutionAcknowledgeWithBoundary(plan, receipt, coordination, nullptr, output);
}

RgnStatus rgnExecutionAcknowledgeWithBoundary(RgnPlan* plan,
                                              const RgnExecutionReceipt* receipt,
                                              const RgnRevision* coordination,
                                              const RgnRevision* steeringBoundary,
                                              RgnExecutionReport* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    const auto owner = session(*plan);
    if ((!owner && !plan->execution) || !output)
        return rgnInvalid;
    const auto received = decodeExecutionReceipt(receipt, coordination, steeringBoundary);
    if (!received)
        return rgnInvalid;
    const CallGuard call;
    try {
        const auto update = owner ? owner->acknowledge(*received)
                                  : std::optional{plan->execution->acknowledge(*received)};
        if (!update)
            return rgnInvalid;
        executionReport(*output, *plan, *update);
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
    const auto owner = session(*plan);
    if ((!owner && !plan->execution) || !output)
        return rgnInvalid;
    const CallGuard call;
    const auto update = owner ? owner->requestInterruption()
                              : std::optional{plan->execution->requestInterruption()};
    if (!update)
        return rgnInvalid;
    executionReport(*output, *plan, *update);
    return rgnReady;
}
RgnStatus rgnExecutionSample(RgnPlan* plan,
                             uint64_t sequence,
                             const RgnRevision* currentSource,
                             uint64_t maximumWork,
                             RgnExecutionSamples* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    const auto owner = session(*plan);
    if ((!plan->execution && (!owner || !owner->execution())) || !currentSource || !output)
        return rgnInvalid;
    *output = {};
    const auto* command = pendingExecution(*plan);
    if (!command || command->sequence() != sequence
        || command->kind() != MovementCommandKind::advance)
        return rgnAbsent;
    auto& world = executionWorld(*plan);
    if (revision(*currentSource) != command->candidate().sourceRevision()
        || revision(*currentSource) != world.revision())
        return rgnStale;
    const CallGuard call;
    WorkBudget work(maximumWork);
    const auto bytes = plan->executionSettings.maximumSamplingBytes;
    auto& memory = *std::pmr::new_delete_resource();
    const auto sample = [&](double time) {
        return sampleMovement(
            *command->model(), command->candidate(), time, world, bytes, work, memory);
    };
    const auto begin = sample(command->begin());
    if (begin.status != MovementStatus::ready) {
        output->work = work.used();
        return wire(begin.status);
    }
    const auto end = sample(command->end());
    output->work = work.used();
    if (end.status != MovementStatus::ready)
        return wire(end.status);
    output->begin = wire(begin.sample);
    output->end = wire(end.sample);
    return rgnReady;
}
