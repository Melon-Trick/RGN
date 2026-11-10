// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/execution.h>
#include <rgn/motion/avoidance.h>
#include <rgn/support/quota_resource.h>
#include "detail/guide_recovery.h"
#include "detail/phase_world.h"
#include "detail/stopped_observation.h"
#include "phase_semantics.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn {
namespace {
bool validRecoveryContinuation(RecoveryContinuation value) noexcept {
    switch (value) {
        case RecoveryContinuation::stop:
        case RecoveryContinuation::replan:
        case RecoveryContinuation::waitForObservation:
            return true;
    }
    return false;
}
RecoveryAction recoveryAction(RecoveryContinuation continuation) noexcept {
    switch (continuation) {
        case RecoveryContinuation::replan:
            return RecoveryAction::stopThenReplan;
        case RecoveryContinuation::waitForObservation:
            return RecoveryAction::waitForObservation;
        default:
            return RecoveryAction::stop;
    }
}
ExecutionProblem movement(MovementStatus status) {
    return {ExecutionIssue::movementFailure, status};
}
bool finite(const MovementObservation& o) {
    return std::isfinite(o.time) && o.state.position.finite() && o.state.velocity.finite();
}
bool terminal(ExecutionPhase phase) {
    return phase == ExecutionPhase::completed || phase == ExecutionPhase::interrupted
           || phase == ExecutionPhase::failed;
}
bool transient(ExecutionIssue issue) {
    return issue == ExecutionIssue::outcomeUnknown || issue == ExecutionIssue::invalidReceipt;
}
bool valid(const ExecutionProblem& problem) {
    switch (problem.issue) {
        case ExecutionIssue::none:
            return problem.movement == MovementStatus::ready
                   && problem.refusal == MovementRefusal::none;
        case ExecutionIssue::movementFailure:
            return problem.movement != MovementStatus::ready
                   && (problem.refusal == MovementRefusal::none
                       || problem.movement == MovementStatus::refused
                       || problem.movement == MovementStatus::unsupported);
        case ExecutionIssue::invalidSettings:
        case ExecutionIssue::invalidInput:
        case ExecutionIssue::staleObservation:
        case ExecutionIssue::deviation:
        case ExecutionIssue::ownership:
        case ExecutionIssue::outcomeUnknown:
        case ExecutionIssue::invalidReceipt:
        case ExecutionIssue::declined:
            return problem.movement == MovementStatus::ready
                   && problem.refusal == MovementRefusal::none;
        default:
            return false;
    }
}

MovementStatus validateSteeringTarget(const SteeringPhaseTarget& steering,
                                      const MovementObservation& observation,
                                      const MovementWorld& world) {
    if (steering.world != &world || steering.body.value != observation.body.value
        || !steering.epoch.frame.identity || !steering.epoch.frame.revision
        || !validSteeringSettings(steering.limits)
        || (steering.velocity && !steering.velocity->finite())
        || (steering.angularVelocity
            && (!steering.angularVelocity->finite() || !steering.facing || !steering.limits.facing))
        || (steering.facing
            && (!steering.facing->forward.finite() || !steering.facing->angularVelocity.finite()
                || (steering.facing->upHint && !steering.facing->upHint->finite()))))
        return MovementStatus::invalidInput;
    if (steering.source != observation.source || steering.observationVersion != observation.version
        || steering.epoch.time != observation.time
        || steering.epoch.frame != steering.world->steeringFrame()
        || (steering.facing && steering.facing->epoch != steering.epoch))
        return MovementStatus::stale;
    return MovementStatus::ready;
}
}
MovementExecution::MovementExecution(std::shared_ptr<const MovementModel> model,
                                     MovementCandidate candidate,
                                     MovementWorld& world,
                                     MovementExecutionSettings settings,
                                     SourceRevision execution,
                                     WorkBudget& work,
                                     std::pmr::memory_resource& upstream,
                                     std::optional<MovementObservation> admission) noexcept
    : model_(std::move(model)), candidate_(candidate), world_(world), settings_(settings),
      execution_(execution), work_(work), upstream_(upstream), observed_(admission) {}
MovementExecution::MovementExecution(std::unique_ptr<MovementSequence> movements,
                                     MovementWorld& world,
                                     const MovementEndpointQueries* queries,
                                     MovementExecutionSettings settings,
                                     MovementChecks checks,
                                     SourceRevision execution,
                                     WorkBudget& work,
                                     std::pmr::memory_resource& upstream,
                                     std::shared_ptr<const MovementPhasePolicy> policy,
                                     std::optional<RegionalMovementWindow> regional,
                                     std::optional<MovementObservation> stoppedDeparture) noexcept
    : movements_(std::move(movements)), queries_(queries), junctionChecks_(checks), world_(world),
      settings_(settings), execution_(execution), work_(work), upstream_(upstream),
      observed_(stoppedDeparture), policy_(std::move(policy)), regional_(std::move(regional)) {
    if (policy_ && policy_.use_count() > 0)
        policyRevision_ = policy_->revision();
    if (movements_ && !movements_->phases().empty()) {
        model_ = movements_->phases().front().model;
        candidate_ = movements_->phases().front().candidate;
    }
}
MovementExecution::Leave::~Leave() {
    // Release only after the outer callback stack has unwound. A pending
    // command may already have effects and still requires reconciliation.
    if (terminal(owner.phase_) && !owner.pending_
        && owner.authority_ == ExecutionAuthority::notOwned) {
        // Retire P regional guide phases with their windows in O(P) time and
        // O(1) extra storage, excluding model/allocator teardown. Terminal
        // stop and arrival observations remain valid without either lease.
        if (owner.regional_)
            owner.movements_.reset();
        owner.successor_.reset();
        owner.regional_.reset();
    }
    owner.busy_ = false;
}
bool NavigationRecoverySettings::valid() const noexcept {
    return validRecoveryContinuation(afterDeviation) && validRecoveryContinuation(afterStaleInput)
           && (!rejoin
               || (std::isfinite(rejoin->maximumPositionError) && rejoin->maximumPositionError >= 0
                   && std::isfinite(rejoin->maximumVelocityError)
                   && rejoin->maximumVelocityError >= 0));
}
ExecutionReport MovementExecution::report() const noexcept {
    return {phase_,
            authority_,
            problem_,
            phaseBegin_ + elapsed_,
            interruptRequested_,
            work_.used(),
            peakSamplingBytes_,
            movementIndex_,
            elapsed_,
            peakPreparationBytes_,
            policyReport_,
            recoveryNeeded_,
            recoveryAction_
                ? std::optional{ExecutionRecoveryReport{*recoveryAction_, bool(stopped())}}
                : std::nullopt};
}
std::optional<MovementObservation> MovementExecution::arrival() const noexcept {
    return phase_ == ExecutionPhase::completed && authority_ == ExecutionAuthority::notOwned
               ? observed_
               : std::nullopt;
}
std::optional<MovementObservation> MovementExecution::stopped() const noexcept {
    return phase_ == ExecutionPhase::interrupted && interruptIssued_ && !pending_
                   && authority_ == ExecutionAuthority::notOwned
               ? observed_
               : std::nullopt;
}
std::size_t MovementExecution::regionalResidentBytes() const noexcept {
    return (regional_ ? regional_->residentBytes() : 0)
           + (successor_ ? successor_->window.residentBytes() : 0);
}
std::optional<RegionalExecutionFrontier> MovementExecution::regionalFrontier() const noexcept {
    if (busy_ || phase_ != ExecutionPhase::active || !phaseFinished_ || !successor_
        || movementIndex_ + 1 != movements_->phases().size() || interruptRequested_
        || problem_.issue != ExecutionIssue::none)
        return {};
    return RegionalExecutionFrontier{successor_->permit, recoveryNeeded_};
}
std::optional<MovementObservation> MovementExecution::steeringFrontier() const noexcept {
    if (busy_ || pending_ || movements_ || !steeringBoundary_ || !phaseFinished_
        || phase_ != ExecutionPhase::active || authority_ != ExecutionAuthority::owned
        || interruptRequested_)
        return {};
    return observed_;
}
std::optional<MovementEngagement> MovementExecution::engagement() const noexcept {
    if (busy_ || pending_ || phase_ != ExecutionPhase::active || phaseFinished_
        || authority_ != ExecutionAuthority::owned || interruptRequested_
        || problem_.issue != ExecutionIssue::none || !observed_ || observed_->owner != execution_
        || !candidate_ || !model_ || elapsed_ >= candidate_->request().duration
        || observed_->time != startTime_ + (movements_ ? phaseBegin_ : 0) + elapsed_
        || coherent().issue != ExecutionIssue::none)
        return {};
    return MovementEngagement{*observed_, sequence_, elapsed_, *candidate_, model_};
}
bool MovementExecution::validSettings() const noexcept {
    return std::isfinite(settings_.positionTolerance) && settings_.positionTolerance >= 0
           && std::isfinite(settings_.velocityTolerance) && settings_.velocityTolerance >= 0
           && std::isfinite(settings_.timeTolerance) && settings_.timeTolerance >= 0
           && std::isfinite(settings_.maximumStep) && settings_.maximumStep > 0
           && (!settings_.recovery || settings_.recovery->valid())
           && (!junctionChecks_
               || (std::isfinite(junctionChecks_->positionTolerance)
                   && junctionChecks_->positionTolerance >= 0
                   && std::isfinite(junctionChecks_->velocityTolerance)
                   && junctionChecks_->velocityTolerance >= 0));
}
ExecutionProblem MovementExecution::coherent() const noexcept {
    if (regional_ && !regional_->current())
        return movement(MovementStatus::stale);
    if (policy_) {
        if (policy_.use_count() == 0)
            return {ExecutionIssue::invalidInput};
        if (!movements_)
            return {ExecutionIssue::invalidInput};
        if (policy_->revision() != policyRevision_
            || policy_->inputRevision() != movements_->revision())
            return movement(MovementStatus::stale);
    }
    if (movements_) {
        if (world_.revision() != movements_->sourceRevision())
            return movement(MovementStatus::stale);
        if (movements_->queryRevision()) {
            if (!queries_)
                return {ExecutionIssue::invalidInput};
            if (queries_->revision() != *movements_->queryRevision())
                return movement(MovementStatus::stale);
        }
        if (movements_->phases().empty())
            return {};
    }
    if (!model_ || !candidate_)
        return {ExecutionIssue::invalidInput};
    if (world_.revision() != candidate_->sourceRevision()
        || model_->revision() != candidate_->modelRevision())
        return movement(MovementStatus::stale);
    return {};
}
ExecutionProblem MovementExecution::admit() {
    if (admissionChecked_ || !movements_)
        return {};
    if (const auto problem = validateSequence(*movements_,
                                              regional_ ? &*regional_ : nullptr,
                                              observed_ ? &observed_->state : nullptr);
        problem.issue != ExecutionIssue::none)
        return problem;
    admissionChecked_ = true;
    return coherent();
}
ExecutionProblem MovementExecution::validateSequence(const MovementSequence& sequence,
                                                     const RegionalMovementWindow* window,
                                                     const MovementState* stoppedDeparture) {
    const auto& guide = sequence.request();
    const auto phases = sequence.phases();
    if (window) {
        const auto& endpoints = window->endpoints().request;
        const bool connected = stoppedDeparture && guide.initial == *stoppedDeparture
                               && !phases.empty()
                               && phases.front().candidate.request().terminal == endpoints.initial;
        if ((guide.initial != endpoints.initial && !connected)
            || guide.terminal != endpoints.terminal || guide.body.value != endpoints.body.value)
            return {ExecutionIssue::invalidInput};
    }
    double begin = 0;
    auto initial = guide.initial;
    // P phases: one O(P) admission scan, O(1) extra storage. Later ticks inspect
    // only active/query/world epochs, and the next model before its admission.
    // No O(P) rescan/list copy per tick or per-phase controller/heap.
    // Endpoint preparation/sampling/host validation and allocator costs excluded.
    for (const auto& phase : phases) {
        if (!work_.consume(1))
            return movement(MovementStatus::workLimit);
        const auto& request = phase.candidate.request();
        if (!phase.model || request.initial != initial || request.body.value != guide.body.value
            || phase.begin != begin || !std::isfinite(request.duration) || request.duration <= 0
            || !std::isfinite(phase.end) || phase.end <= begin
            || phase.end != begin + request.duration)
            return {ExecutionIssue::invalidInput};
        if (phase.model->revision() != phase.candidate.modelRevision()
            || phase.candidate.sourceRevision() != sequence.sourceRevision())
            return movement(MovementStatus::stale);
        initial = request.terminal;
        begin = phase.end;
    }
    if (initial != guide.terminal || begin != sequence.duration())
        return {ExecutionIssue::invalidInput};
    return {};
}
MovementStatus MovementExecution::stageRegional(std::unique_ptr<MovementSequence>& sequence,
                                                std::optional<RegionalMovementWindow>& window,
                                                const MovementWorld& world,
                                                SourceRevision permit,
                                                std::size_t maximumRegionalBytes,
                                                bool coordinationRequired) {
    if (busy_ || pending_ || successor_ || interruptRequested_
        || (phase_ != ExecutionPhase::ready && phase_ != ExecutionPhase::active))
        return MovementStatus::refused;
    if (!regional_ || !movements_ || policy_ || queries_ || !junctionChecks_ || !sequence || !window
        || sequence->queryRevision())
        return MovementStatus::unsupported;
    if (&world != &world_ || !permit.identity || !permit.revision || sequence->phases().empty()
        || movements_->phases().empty() || window->revision() == regional_->revision())
        return MovementStatus::invalidInput;
    const auto boundary = guideBegin_ + movements_->duration();
    if (!std::isfinite(boundary + sequence->duration())
        || boundary <= guideBegin_ + movements_->phases().back().begin
        || boundary + sequence->phases().front().end <= boundary)
        return MovementStatus::numericRange;
    busy_ = true;
    Leave leave{*this};
    if (!work_.consume(1))
        return MovementStatus::workLimit;
    const auto currentBytes = regional_->residentBytes();
    if (currentBytes > maximumRegionalBytes
        || window->residentBytes() > maximumRegionalBytes - currentBytes)
        return MovementStatus::memoryLimit;
    if (!window->current() || sequence->sourceRevision() != world_.revision()
        || coherent().issue != ExecutionIssue::none)
        return MovementStatus::stale;
    if (regional_->endpoints().terminalAnchor != window->endpoints().initialAnchor
        || movements_->request().terminal != sequence->request().initial
        || movements_->request().body.value != sequence->request().body.value)
        return MovementStatus::invalidInput;
    if (const auto problem = validateSequence(*sequence, &*window);
        problem.issue != ExecutionIssue::none)
        return problem.movement == MovementStatus::ready ? MovementStatus::invalidInput
                                                         : problem.movement;
    if (!window->current() || coherent().issue != ExecutionIssue::none)
        return MovementStatus::stale;
    if (interruptRequested_ || problem_.issue != ExecutionIssue::none)
        return MovementStatus::refused;
    successor_.emplace(
        RegionalSuccessor{std::move(*window), std::move(sequence), permit, coordinationRequired});
    window.reset();
    return MovementStatus::ready;
}
MovementPreparation MovementExecution::preparePhase(std::size_t index,
                                                    const MovementObservation& observation,
                                                    const AvoidancePhaseInput* avoidance,
                                                    std::optional<SourceRevision>& coordination) {
    const auto phases = movements_->phases();
    const auto& base = phases[index];
    auto request = base.candidate.request();
    request.initial = observation.state;
    if (!policy_)
        return prepareMovement(*base.model, request, world_, *junctionChecks_, work_, upstream_);
    MovementPreparation result{MovementStatus::invalidInput, MovementRefusal::none, {}, {}};
    const auto before = work_.used();
    std::size_t policyPeak = 0;
    double maximumCost = base.candidate.program().cost;
    std::optional<SteeringPhaseTarget> steering;
    const MovementPhaseContext phase{*movements_,
                                     observation,
                                     index,
                                     detail::editablePhaseVelocity(phases, index),
                                     avoidance,
                                     detail::editableSteeringPose(phases, index)};
    const auto health = [&] {
        if (const auto p = coherent(); p.issue != ExecutionIssue::none)
            return p.movement == MovementStatus::ready ? MovementStatus::invalidInput : p.movement;
        if (base.model->revision() != base.candidate.modelRevision())
            return MovementStatus::stale;
        if (steering && steering->world->steeringFrame() != steering->epoch.frame)
            return MovementStatus::stale;
        if (work_.exhausted())
            return MovementStatus::workLimit;
        if (interruptRequested_ || problem_.issue != ExecutionIssue::none)
            return MovementStatus::invalidInput;
        return MovementStatus::ready;
    };
    try {
        result.status = health();
        if (policy_ && result.status == MovementStatus::ready) {
            policyReport_ = MovementPhasePolicyReport{
                policyRevision_, index, MovementStatus::invalidInput, false, 0, 0};
            MovementPhaseTarget target{{MovementStatus::invalidInput, MovementRefusal::none, {}},
                                       0};
            {
                // One callback's scratch retires BEFORE physical preparation.
                // Peak temporary storage is max(policy, physical), not their
                // sum. No callback-local allocation may escape this boundary.
                QuotaResource quota(junctionChecks_->maximumBytes, upstream_);
                try {
                    if (!work_.consume(1))
                        result.status = MovementStatus::workLimit;
                    else {
                        std::pmr::monotonic_buffer_resource scratch(&quota);
                        WorkContext context{work_, scratch};
                        target = policy_->target(phase, context);
                    }
                } catch (const std::bad_alloc&) {
                    result.status = MovementStatus::allocationFailure;
                } catch (...) {
                    result.status = MovementStatus::callbackFailure;
                }
                policyPeak = quota.peak();
                if (quota.exhausted())
                    result.status = MovementStatus::memoryLimit;
                else if (quota.allocationFailed())
                    result.status = MovementStatus::allocationFailure;
            }
            if (result.status == MovementStatus::ready) {
                const auto& endpoint = target.endpoint;
                maximumCost = target.maximumCost;
                if (static_cast<unsigned>(endpoint.status)
                        > static_cast<unsigned>(MovementStatus::phaseLimit)
                    || static_cast<unsigned>(endpoint.refusal)
                           > static_cast<unsigned>(MovementRefusal::endpoint)
                    || bool(endpoint.state) != (endpoint.status == MovementStatus::ready)
                    || (endpoint.status == MovementStatus::ready
                        && endpoint.refusal != MovementRefusal::none)
                    || (target.coordination
                        && (!target.coordination->identity || !target.coordination->revision)))
                    result.status = MovementStatus::invalidInput;
                else {
                    result.status = endpoint.status;
                    result.refusal = endpoint.refusal;
                }
                if (result.status == MovementStatus::ready) {
                    const auto& state = *endpoint.state;
                    // Retain the old value: assigning request.terminal below
                    // must not also change the diagnostic's comparison operand.
                    const auto original = request.terminal;
                    const bool changedPose = state.hostState != original.hostState;
                    const bool changedInitialPose =
                        request.initial.hostState != base.candidate.request().initial.hostState;
                    if (!state.velocity.finite() || state.position != original.position
                        || state.support != original.support
                        || (changedPose
                            && (!phase.adjustableSteeringPose || !target.steering
                                || !target.steering->angularVelocity))
                        || (changedInitialPose
                            && (!index || !target.steering
                                || !detail::editableSteeringPose(phases, index - 1)))
                        || (!phase.adjustableVelocity && state != original)
                        || !std::isfinite(maximumCost) || maximumCost < 0
                        || (target.steering && target.coordination
                            && (!avoidance || !avoidance->permit || !avoidance->selfHullCoversPhase
                                || avoidance->permit->revision != *target.coordination
                                || avoidance->permit->frame != target.steering->epoch.frame)))
                        result.status = MovementStatus::invalidInput;
                    else if (target.steering) {
                        result.status =
                            validateSteeringTarget(*target.steering, observation, world_);
                        if (result.status == MovementStatus::ready && target.steering->velocity
                            && (state.velocity - *target.steering->velocity).length()
                                   > junctionChecks_->velocityTolerance) {
                            result.status = MovementStatus::refused;
                            result.refusal = MovementRefusal::velocity;
                        }
                    }
                    if (result.status == MovementStatus::ready) {
                        request.terminal = state;
                        policyReport_->targetChanged = state != original;
                        coordination = target.coordination;
                        steering = std::move(target.steering);
                    }
                }
            }
        }
        if (const auto status = health(); status != MovementStatus::ready)
            result.status = status;
        if (result.status == MovementStatus::ready) {
            navigation_detail::PhaseWorld checked(
                world_, *policy_, phase, steering ? &*steering : nullptr);
            result =
                prepareMovement(*base.model, request, checked, *junctionChecks_, work_, upstream_);
            if (result.status == MovementStatus::ready
                && (!result.candidate
                    || result.candidate->modelRevision() != base.candidate.modelRevision()))
                result.status = MovementStatus::stale;
            if (policy_ && result.status == MovementStatus::ready) {
                const auto& program = result.candidate->program();
                if (!detail::preservesPhaseEvents(base.candidate, *result.candidate))
                    result.status = MovementStatus::invalidInput;
                else if (program.cost > maximumCost) {
                    result.status = MovementStatus::refused;
                    result.refusal = MovementRefusal::capability;
                }
            }
        }
    } catch (const std::bad_alloc&) {
        result.status = MovementStatus::allocationFailure;
    } catch (...) {
        result.status = MovementStatus::callbackFailure;
    }
    if (const auto status = health(); status != MovementStatus::ready)
        result.status = status;
    if (result.status != MovementStatus::ready)
        result.candidate.reset();
    if (result.status != MovementStatus::refused && result.status != MovementStatus::unsupported)
        result.refusal = MovementRefusal::none;
    if (policyReport_) {
        policyReport_->status = result.status;
        policyReport_->work = work_.used() - before;
        policyReport_->peakBytes = policyPeak;
    }
    peakPreparationBytes_ =
        std::max({peakPreparationBytes_, policyPeak, result.statistics.peakBytes});
    return result;
}
ExecutionUpdate MovementExecution::fail(ExecutionProblem problem) noexcept {
    if (settings_.recovery && settings_.recovery->valid()
        && (!recoveryAction_ || *recoveryAction_ == RecoveryAction::rejoinPath)) {
        // Fixed policy and two scalar errors: O(1) time/retained space, no
        // allocation, graph walk, new grant or actuation. Stop/receipt handling
        // remains below; the selected continuation cannot certify its effects.
        const bool stale = problem.issue == ExecutionIssue::staleObservation
                           || (problem.issue == ExecutionIssue::movementFailure
                               && problem.movement == MovementStatus::stale);
        if (stale || problem.issue == ExecutionIssue::deviation || recoveryAction_)
            recoveryAction_ = recoveryAction(stale ? settings_.recovery->afterStaleInput
                                                   : settings_.recovery->afterDeviation);
    }
    if (problem_.issue == ExecutionIssue::none || transient(problem_.issue))
        problem_ = problem;
    if (authority_ == ExecutionAuthority::owned) {
        phase_ = ExecutionPhase::needsInterruption;
        interruptRequested_ = true;
    } else if (authority_ == ExecutionAuthority::unknown)
        phase_ = ExecutionPhase::awaitingReceipt;
    else
        phase_ = ExecutionPhase::failed;
    return update(ExecutionEvent::failed);
}
ExecutionProblem MovementExecution::compare(const MovementObservation& observation,
                                            double elapsed,
                                            bool atTerminal,
                                            std::optional<MovementState>* reference) {
    if (reference)
        reference->reset();
    if (const auto problem = coherent(); problem.issue != ExecutionIssue::none)
        return problem;
    if (observation.source != candidate_->sourceRevision())
        return movement(MovementStatus::stale);
    const auto time = startTime_ + (movements_ ? phaseBegin_ : 0) + elapsed;
    if (!std::isfinite(time))
        return movement(MovementStatus::numericRange);
    if (std::abs(observation.time - time) > settings_.timeTolerance)
        return {ExecutionIssue::deviation};
    MovementState expected = candidate_->request().terminal;
    if (!atTerminal) {
        const auto sampled = sampleMovement(*model_,
                                            *candidate_,
                                            elapsed,
                                            world_,
                                            settings_.maximumSamplingBytes,
                                            work_,
                                            upstream_);
        peakSamplingBytes_ = std::max(peakSamplingBytes_, sampled.statistics.peakBytes);
        if (sampled.status != MovementStatus::ready)
            return movement(sampled.status);
        if (sampled.sample.contact && sampled.sample.contact->support != observation.state.support)
            return {ExecutionIssue::deviation};
        expected.position = sampled.sample.position;
        expected.velocity = sampled.sample.velocity;
        expected.hostState = sampled.sample.hostState;
    }
    // Reuse this phase sample for classification: O(1) stack state, no second
    // model/world sampling pass or allocation. Sampling still spends its usual
    // work/scratch grant; no extrapolation after a failed source/time check.
    if (reference)
        *reference = expected;
    if ((observation.state.position - expected.position).length() > settings_.positionTolerance
        || (observation.state.velocity - expected.velocity).length() > settings_.velocityTolerance
        || observation.state.hostState != expected.hostState)
        return {ExecutionIssue::deviation};
    if (atTerminal && observation.state.support != expected.support)
        return {ExecutionIssue::deviation};
    if (!atTerminal && candidate_->program().contact == MovementContact::continuousSupport
        && !observation.state.support)
        return {ExecutionIssue::deviation};
    return {};
}
ExecutionProposal
MovementExecution::issue(MovementCommandKind kind, const MovementObservation& before, double end) {
    return issue(kind, before, end, model_, *candidate_, coordination_, steeringBoundary_);
}
ExecutionProposal MovementExecution::issue(MovementCommandKind kind,
                                           const MovementObservation& before,
                                           double end,
                                           std::shared_ptr<const MovementModel> model,
                                           MovementCandidate candidate,
                                           std::optional<SourceRevision> coordination,
                                           std::optional<SourceRevision> steeringBoundary,
                                           std::optional<std::size_t> recoveryTarget) {
    const auto index =
        recoveryTarget.value_or(movementIndex_ + (kind == MovementCommandKind::transition ? 1 : 0));
    const bool transfer = successor_ && kind == MovementCommandKind::transition
                          && index == movements_->phases().size();
    const bool last = !movements_ || index + 1 == movements_->phases().size();
    const bool frontier = successor_ && last && kind == MovementCommandKind::advance
                          && end == candidate.request().duration;
    std::optional<SourceRevision> regionalRevision, continuation;
    if (regional_ && kind != MovementCommandKind::interrupt) {
        if (!regional_->current())
            return {fail(movement(MovementStatus::stale)), {}};
        regionalRevision = regional_->revision();
    }
    if (transfer || frontier) {
        const auto& first = successor_->sequence->phases().front();
        if (!successor_->window.current()
            || first.model->revision() != first.candidate.modelRevision())
            return {fail(movement(MovementStatus::stale)), {}};
        const auto boundaryTime = startTime_ + (guideBegin_ + movements_->duration());
        const auto firstEndTime = boundaryTime + first.end;
        if (!std::isfinite(firstEndTime) || firstEndTime <= boundaryTime)
            return {fail(movement(MovementStatus::numericRange)), {}};
        continuation = successor_->permit;
        if (transfer)
            regionalRevision = successor_->window.revision();
    }
    if (sequence_ == std::numeric_limits<std::uint64_t>::max())
        return {fail(movement(MovementStatus::numericRange)), {}};
    const bool release = transfer ? successor_->sequence->phases().size() == 1
                                  : last && !successor_ && !steeringBoundary;
    pending_ = MovementCommand(execution_,
                               ++sequence_,
                               kind,
                               before,
                               candidate,
                               std::move(model),
                               kind == MovementCommandKind::transition ? 0 : elapsed_,
                               end,
                               release,
                               coordination,
                               regionalRevision,
                               continuation,
                               steeringBoundary);
    pendingRecovery_ = recoveryTarget;
    authority_ = ExecutionAuthority::unknown;
    phase_ = ExecutionPhase::awaitingReceipt;
    if (kind == MovementCommandKind::interrupt)
        interruptIssued_ = true;
    return {update(ExecutionEvent::commandReady), pending_};
}
bool MovementExecution::canRecover(const MovementObservation& observation,
                                   double elapsed) const noexcept {
    if (!policy_ || !movements_ || movementIndex_ + 1 >= movements_->phases().size() || regional_
        || coordination_ || steeringBoundary_ || interruptRequested_
        || problem_.issue != ExecutionIssue::none)
        return false;
    const auto limits = policy_->guideRecovery();
    if (!limits || !limits->maximumPhases)
        return false;
    if (settings_.recovery) {
        const auto& envelope = settings_.recovery->rejoin;
        if (!envelope)
            return false;
        const auto& expected = candidate_->request().terminal;
        if ((observation.state.position - expected.position).length()
                > envelope->maximumPositionError
            || (observation.state.velocity - expected.velocity).length()
                   > envelope->maximumVelocityError)
            return false;
    }
    return matchesBoundary(observation, elapsed);
}
bool MovementExecution::canRetarget(const MovementObservation& observation,
                                    double elapsed,
                                    const MovementState& expected) const noexcept {
    if (!settings_.recovery || !settings_.recovery->rejoinDuringPhase || !settings_.recovery->rejoin
        || !movements_ || !policy_ || regional_ || coordination_ || steeringBoundary_
        || interruptRequested_ || problem_.issue != ExecutionIssue::none || !std::isfinite(elapsed)
        || elapsed < 0 || elapsed >= candidate_->request().duration
        || observation.state.hostState != expected.hostState
        || observation.state.support != expected.support)
        return false;
    const auto limits = policy_->guideRecovery();
    if (!limits || !limits->maximumPhases)
        return false;
    const auto& envelope = *settings_.recovery->rejoin;
    const auto remaining = candidate_->request().duration - elapsed;
    const auto nextBegin = phaseBegin_ + elapsed;
    const auto end = phaseBegin_ + candidate_->request().duration;
    return std::isfinite(nextBegin) && std::isfinite(end) && nextBegin + remaining == end
           && observation.time == startTime_ + nextBegin
           && observation.time + remaining == startTime_ + end
           && (observation.state.position - expected.position).length()
                  <= envelope.maximumPositionError
           && (observation.state.velocity - expected.velocity).length()
                  <= envelope.maximumVelocityError;
}
ExecutionProposal MovementExecution::proposeRetarget(const MovementObservation& observation) {
    if (observation.version == observed_->version
        && (observation.state != observed_->state || observation.time != observed_->time))
        return {fail({ExecutionIssue::staleObservation}), {}};
    const auto limits = policy_->guideRecovery();
    if (!limits)
        return {fail({ExecutionIssue::deviation}), {}};
    recoveryNeeded_ = true;
    recoveryAction_ = RecoveryAction::rejoinPath;
    observed_ = observation;
    const auto prepared = navigation_detail::preparePhaseRetarget(*movements_,
                                                                  movementIndex_,
                                                                  *candidate_,
                                                                  elapsed_,
                                                                  observation,
                                                                  *policy_,
                                                                  limits->maximumCost,
                                                                  world_,
                                                                  *junctionChecks_,
                                                                  work_,
                                                                  upstream_);
    peakPreparationBytes_ = std::max(peakPreparationBytes_, prepared.statistics.peakBytes);
    if (const auto problem = coherent(); problem.issue != ExecutionIssue::none)
        return {fail(problem), {}};
    if (interruptRequested_ || problem_.issue != ExecutionIssue::none)
        return {update(ExecutionEvent::failed), {}};
    if (prepared.status != MovementStatus::ready)
        return {fail({ExecutionIssue::movementFailure, prepared.status, prepared.refusal}), {}};
    return issue(MovementCommandKind::retarget, observation, 0, model_, *prepared.candidate, {});
}
ExecutionProposal MovementExecution::proposeRecovery(const MovementObservation& observation) {
    if (observation.version == observed_->version
        && (observation.state != observed_->state || observation.time != observed_->time))
        return {fail({ExecutionIssue::staleObservation}), {}};
    const auto limits = policy_->guideRecovery();
    if (!limits)
        return {fail({ExecutionIssue::deviation}), {}};
    recoveryNeeded_ = true;
    if (settings_.recovery)
        recoveryAction_ = RecoveryAction::rejoinPath;
    observed_ = observation;
    const auto bridge = navigation_detail::prepareGuideRecovery(*movements_,
                                                                movementIndex_ + 1,
                                                                observation,
                                                                *policy_,
                                                                *limits,
                                                                world_,
                                                                *junctionChecks_,
                                                                work_,
                                                                upstream_);
    peakPreparationBytes_ = std::max(peakPreparationBytes_, bridge.peakBytes);
    if (const auto problem = coherent(); problem.issue != ExecutionIssue::none)
        return {fail(problem), {}};
    if (interruptRequested_ || problem_.issue != ExecutionIssue::none)
        return {update(ExecutionEvent::failed), {}};
    if (bridge.movement.status != MovementStatus::ready)
        return {
            fail(
                {ExecutionIssue::movementFailure, bridge.movement.status, bridge.movement.refusal}),
            {}};
    const auto& phase = movements_->phases()[bridge.targetPhase];
    if (phase.model->revision() != bridge.movement.candidate->modelRevision())
        return {fail(movement(MovementStatus::stale)), {}};
    return issue(MovementCommandKind::transition,
                 observation,
                 0,
                 phase.model,
                 *bridge.movement.candidate,
                 {},
                 {},
                 bridge.targetPhase);
}
bool MovementExecution::matchesBoundary(const MovementObservation& observation,
                                        double elapsed) const noexcept {
    const auto& expected = candidate_->request().terminal;
    const auto time = startTime_ + phaseBegin_ + elapsed;
    return std::isfinite(time) && std::abs(observation.time - time) <= settings_.timeTolerance
           && observation.state.support == expected.support
           && observation.state.hostState == expected.hostState;
}
ExecutionProposal
MovementExecution::proposeRegionalContinuation(const MovementObservation& observation,
                                               SourceRevision renewedPermit) {
    return continueRegional(observation, renewedPermit, nullptr);
}
ExecutionProposal MovementExecution::proposeCoordinatedRegionalContinuation(
    const MovementObservation& observation,
    const MovementPhasePermit& coordination,
    std::optional<SourceRevision> renewedPermit) {
    return continueRegional(observation, renewedPermit, &coordination);
}
ExecutionProposal MovementExecution::continueRegional(const MovementObservation& observation,
                                                      std::optional<SourceRevision> renewedPermit,
                                                      const MovementPhasePermit* coordination) {
    if (!regionalFrontier())
        return {update(ExecutionEvent::ignored), {}};
    busy_ = true;
    Leave leave{*this};
    if (!finite(observation) || observation.body.value != candidate_->request().body.value
        || (renewedPermit
            && (!renewedPermit->identity || !renewedPermit->revision
                || *renewedPermit == successor_->permit)))
        return {fail({ExecutionIssue::invalidInput}), {}};
    if (observation.version < observed_->version || observation.time < observed_->time
        || (observation.version == observed_->version
            && (observation.state != observed_->state || observation.time != observed_->time
                || observation.owner != observed_->owner
                || observation.source != observed_->source)))
        return {fail({ExecutionIssue::staleObservation}), {}};
    if (observation.owner != execution_) {
        authority_ = ExecutionAuthority::notOwned;
        observed_ = observation;
        return {fail({ExecutionIssue::ownership}), {}};
    }
    if (!work_.consume(1))
        return {fail(movement(MovementStatus::workLimit)), {}};
    if (const auto problem = compare(observation, elapsed_, true);
        problem.issue != ExecutionIssue::none
        && (problem.issue != ExecutionIssue::deviation || !renewedPermit))
        return {fail(problem), {}};
    if (renewedPermit
        && (!matchesBoundary(observation, elapsed_)
            || observation.state == successor_->sequence->request().initial))
        return {fail({ExecutionIssue::deviation}), {}};
    return proposeRegionalTransition(observation, renewedPermit, coordination);
}
ExecutionProposal
MovementExecution::proposeRegionalTransition(const MovementObservation& observation,
                                             std::optional<SourceRevision> renewedPermit,
                                             const MovementPhasePermit* coordination) {
    const auto& sequence = *successor_->sequence;
    if (!successor_->window.current() || sequence.sourceRevision() != world_.revision())
        return {fail(movement(MovementStatus::stale)), {}};
    if (!renewedPermit && observation.state != sequence.request().initial)
        return {fail({ExecutionIssue::deviation}), {}};
    const auto& first = sequence.phases().front();
    // O(1) metadata work and one requirement flag per staged window. Peer
    // validation and physical preparation have their separate existing grants.
    if (successor_->coordinationRequired != bool(coordination))
        return {fail(movement(MovementStatus::refused)), {}};
    if (coordination
        && (!coordination->revision.identity || !coordination->revision.revision
            || !coordination->population.identity || !coordination->population.revision
            || !coordination->frame.identity || !coordination->frame.revision
            || coordination->body.value != observation.body.value
            || coordination->observationVersion != observation.version
            || coordination->sampledAt != observation.time
            || coordination->duration != first.candidate.request().duration))
        return {fail(movement(MovementStatus::stale)), {}};
    const auto coordinationRevision =
        coordination ? std::optional{coordination->revision} : std::nullopt;
    const auto boundary = guideBegin_ + movements_->duration();
    if (!std::isfinite(boundary + sequence.duration()) || boundary <= phaseBegin_
        || boundary + first.end <= boundary)
        return {fail(movement(MovementStatus::numericRange)), {}};
    if (first.model->revision() != first.candidate.modelRevision())
        return {fail(movement(MovementStatus::stale)), {}};
    // One preparation of the existing first phase, with O(1) retained state
    // and no search, guide copy or region load. The world's trajectory checks
    // and model scratch stay under the original cumulative work/byte limits.
    auto request = first.candidate.request();
    request.initial = observation.state;
    const auto prepared =
        prepareMovement(*first.model, request, world_, *junctionChecks_, work_, upstream_);
    peakPreparationBytes_ = std::max(peakPreparationBytes_, prepared.statistics.peakBytes);
    if (prepared.status != MovementStatus::ready)
        return {fail({ExecutionIssue::movementFailure, prepared.status, prepared.refusal}), {}};
    if (const auto problem = coherent(); problem.issue != ExecutionIssue::none)
        return {fail(problem), {}};
    if (!prepared.candidate
        || prepared.candidate->modelRevision() != first.candidate.modelRevision())
        return {fail(movement(MovementStatus::stale)), {}};
    if (interruptRequested_ || problem_.issue != ExecutionIssue::none)
        return {update(ExecutionEvent::failed), {}};
    observed_ = observation;
    if (renewedPermit)
        successor_->permit = *renewedPermit;
    return issue(MovementCommandKind::transition,
                 observation,
                 0,
                 first.model,
                 *prepared.candidate,
                 coordinationRevision);
}
ExecutionProposal MovementExecution::propose(const MovementObservation& observation,
                                             double requestedStep,
                                             const AvoidancePhaseInput* avoidance) {
    if (busy_)
        return {fail({ExecutionIssue::invalidInput}), {}};
    busy_ = true;
    Leave leave{*this};
    if (pending_)
        return {update(ExecutionEvent::awaitingReceipt), {}};
    if (terminal(phase_))
        return {update(ExecutionEvent::none), {}};
    if (interruptRequested_ && authority_ == ExecutionAuthority::owned) {
        if (interruptIssued_)
            return {update(ExecutionEvent::none), {}};
        // Stop intent uses the last confirmed body identity; the target resolves
        // its CURRENT state. No stale model callback or renewed navigation grant.
        return issue(MovementCommandKind::interrupt, *observed_, elapsed_);
    }
    if (!validSettings())
        return {fail({ExecutionIssue::invalidSettings}), {}};
    if (avoidance && !policy_)
        return {fail(movement(MovementStatus::unsupported)), {}};
    if (const auto problem = coherent(); problem.issue != ExecutionIssue::none)
        return {fail(problem), {}};
    const auto body = movements_ ? movements_->request().body : candidate_->request().body;
    if (!finite(observation) || observation.body.value != body.value
        || !std::isfinite(requestedStep) || requestedStep <= 0)
        return {fail({ExecutionIssue::invalidInput}), {}};
    if (phase_ != ExecutionPhase::ready) {
        if (!observed_ || observation.version < observed_->version)
            return {fail({ExecutionIssue::staleObservation}), {}};
        if (observation.owner != execution_) {
            authority_ = ExecutionAuthority::notOwned;
            observed_ = observation;
            return {fail({ExecutionIssue::ownership}), {}};
        }
    }
    const auto source = movements_ ? movements_->sourceRevision() : candidate_->sourceRevision();
    if (observation.source != source)
        return {fail(movement(MovementStatus::stale)), {}};
    if (!movements_ && phaseFinished_)
        return {update(ExecutionEvent::none), {}};
    if (!work_.consume(1))
        return {fail(movement(MovementStatus::workLimit)), {}};
    if (phase_ == ExecutionPhase::ready) {
        if (observed_) {
            const auto& original = *observed_;
            const auto matches =
                movements_
                    ? navigation_detail::confirmsStoppedState(original, observation)
                    : observation.version == original.version && observation.time == original.time
                          && observation.source == original.source
                          && observation.body.value == original.body.value;
            if (!matches)
                return {fail({ExecutionIssue::staleObservation}), {}};
        }
        if (observation.owner)
            return {fail({ExecutionIssue::ownership}), {}};
        const auto initial =
            movements_ ? movements_->request().initial : candidate_->request().initial;
        if (observation.state != initial)
            return {fail({ExecutionIssue::deviation}), {}};
        if (const auto problem = admit(); problem.issue != ExecutionIssue::none)
            return {fail(problem), {}};
        startTime_ = observation.time;
        observed_ = observation;
        if (movements_ && movements_->phases().empty()) {
            phase_ = ExecutionPhase::completed;
            return {update(ExecutionEvent::completed), {}};
        }
        if (policy_) {
            std::optional<SourceRevision> coordination;
            const auto prepared = preparePhase(0, observation, avoidance, coordination);
            if (interruptRequested_ || problem_.issue != ExecutionIssue::none)
                return {update(ExecutionEvent::failed), {}};
            if (prepared.status != MovementStatus::ready)
                return {fail({ExecutionIssue::movementFailure, prepared.status, prepared.refusal}),
                        {}};
            return issue(MovementCommandKind::begin,
                         observation,
                         0,
                         model_,
                         *prepared.candidate,
                         coordination);
        }
        return issue(MovementCommandKind::begin, observation, 0);
    }
    std::optional<MovementState> reference;
    if (const auto problem = compare(observation, elapsed_, phaseFinished_, &reference);
        problem.issue != ExecutionIssue::none) {
        if (problem.issue == ExecutionIssue::deviation && phaseFinished_ && !avoidance
            && canRecover(observation, elapsed_))
            return proposeRecovery(observation);
        if (problem.issue == ExecutionIssue::deviation && !phaseFinished_ && !avoidance && reference
            && canRetarget(observation, elapsed_, *reference))
            return proposeRetarget(observation);
        return {fail(problem), {}};
    }
    if (interruptRequested_ || problem_.issue != ExecutionIssue::none)
        return {update(ExecutionEvent::failed), {}};
    if (phaseFinished_) {
        recoveryNeeded_ = false;
        if (successor_ && movementIndex_ + 1 == movements_->phases().size())
            return proposeRegionalTransition(observation);
        const auto& next = movements_->phases()[movementIndex_ + 1];
        if (next.model->revision() != next.candidate.modelRevision())
            return {fail(movement(MovementStatus::stale)), {}};
        std::optional<SourceRevision> coordination;
        const auto prepared =
            preparePhase(movementIndex_ + 1, observation, avoidance, coordination);
        peakPreparationBytes_ = std::max(peakPreparationBytes_, prepared.statistics.peakBytes);
        if (prepared.status != MovementStatus::ready)
            return {fail({ExecutionIssue::movementFailure, prepared.status, prepared.refusal}), {}};
        if (const auto problem = coherent(); problem.issue != ExecutionIssue::none)
            return {fail(problem), {}};
        if (!prepared.candidate
            || prepared.candidate->modelRevision() != next.candidate.modelRevision())
            return {fail(movement(MovementStatus::stale)), {}};
        if (interruptRequested_ || problem_.issue != ExecutionIssue::none)
            return {update(ExecutionEvent::failed), {}};
        observed_ = observation;
        return issue(MovementCommandKind::transition,
                     observation,
                     0,
                     next.model,
                     *prepared.candidate,
                     coordination);
    }
    const auto span = std::min(requestedStep, settings_.maximumStep);
    const auto end = std::min(candidate_->request().duration, elapsed_ + span);
    if (!std::isfinite(end) || end <= elapsed_)
        return {fail(movement(MovementStatus::numericRange)), {}};
    if (!model_->supportsAdvance(elapsed_, end))
        return {fail(movement(MovementStatus::unsupported)), {}};
    observed_ = observation;
    return issue(MovementCommandKind::advance, observation, end);
}
ExecutionUpdate MovementExecution::acknowledge(const ExecutionReceipt& receipt) {
    if (busy_)
        return fail({ExecutionIssue::invalidInput});
    busy_ = true;
    Leave leave{*this};
    if (!pending_ || receipt.execution != execution_ || receipt.sequence != pending_->sequence())
        return update(ExecutionEvent::ignored);
    if (!valid(receipt.problem)) {
        if (problem_.issue == ExecutionIssue::none || transient(problem_.issue))
            problem_ = {ExecutionIssue::invalidReceipt};
        return update(ExecutionEvent::awaitingReceipt);
    }
    if (receipt.status == ExecutionReceiptStatus::unknown) {
        if (problem_.issue == ExecutionIssue::none)
            problem_ = {ExecutionIssue::outcomeUnknown};
        return update(ExecutionEvent::awaitingReceipt);
    }
    if ((receipt.status != ExecutionReceiptStatus::applied
         && receipt.status != ExecutionReceiptStatus::declined)
        || (receipt.status == ExecutionReceiptStatus::applied
            && (receipt.coordination != pending_->coordination()
                || receipt.regionalRevision != pending_->regionalRevision()
                || receipt.regionalContinuation != pending_->regionalContinuation()
                || receipt.steeringBoundary != pending_->steeringBoundary()))
        || !receipt.observation || !finite(*receipt.observation)
        || receipt.observation->body.value != candidate_->request().body.value
        || receipt.observation->version < pending_->before().version
        || (receipt.status == ExecutionReceiptStatus::applied
            && receipt.observation->version == pending_->before().version)
        || receipt.observation->time < pending_->before().time) {
        if (problem_.issue == ExecutionIssue::none || transient(problem_.issue))
            problem_ = {ExecutionIssue::invalidReceipt};
        return update(ExecutionEvent::awaitingReceipt);
    }
    const auto command = *pending_;
    const auto recovery = pendingRecovery_;
    const auto observation = *receipt.observation;
    pending_.reset();
    pendingRecovery_.reset();
    observed_ = observation;
    authority_ =
        observation.owner == execution_ ? ExecutionAuthority::owned : ExecutionAuthority::notOwned;
    if (transient(problem_.issue))
        problem_ = {};
    if (receipt.status == ExecutionReceiptStatus::declined) {
        fail(receipt.problem.issue == ExecutionIssue::none
                 ? ExecutionProblem{ExecutionIssue::declined}
                 : receipt.problem);
        return update(ExecutionEvent::declined);
    }
    if (command.kind() == MovementCommandKind::retarget) {
        // Effects are facts even if later receipt validation fails. Keep the
        // same guide index/deadline; only the remaining phase's local clock
        // restarts. Old/new candidates were both retained until this receipt.
        phaseBegin_ += elapsed_;
        candidate_ = command.candidate();
        model_ = command.model();
        elapsed_ = 0;
        phaseFinished_ = false;
        recoveryNeeded_ = false;
        if (recoveryAction_ == RecoveryAction::rejoinPath)
            recoveryAction_.reset();
    } else if (command.kind() == MovementCommandKind::transition) {
        // Applied transition changes the active primitive even if a later check
        // reports a problem: interruption must address the motion now in effect.
        if (recovery) {
            phaseBegin_ = guideBegin_ + movements_->phases()[movementIndex_ + 1].begin;
            movementIndex_ = *recovery;
            recoveryNeeded_ = false;
            if (recoveryAction_ == RecoveryAction::rejoinPath)
                recoveryAction_.reset();
        } else if (!movements_) {
            ++movementIndex_;
            phaseBegin_ += elapsed_;
            startTime_ = command.before().time;
            steeringBoundary_ = command.steeringBoundary();
        } else if (command.regionalContinuation()) {
            guideBegin_ += movements_->duration();
            movementIndex_ = 0;
            movements_ = std::move(successor_->sequence);
            regional_ = std::move(successor_->window);
            successor_.reset();
            recoveryNeeded_ = false;
        } else
            ++movementIndex_;
        if (movements_ && !recovery)
            phaseBegin_ = guideBegin_ + movements_->phases()[movementIndex_].begin;
        model_ = command.model();
        candidate_ = command.candidate();
        elapsed_ = 0;
        phaseFinished_ = false;
        coordination_ = command.coordination();
    } else if (command.kind() == MovementCommandKind::begin && policy_) {
        model_ = command.model();
        candidate_ = command.candidate();
        coordination_ = command.coordination();
    }
    // Applied effects/authority are facts even when later checks fail. Never
    // claim rollback, release or stopping merely because navigation refused.
    if (receipt.problem.issue != ExecutionIssue::none)
        return fail(receipt.problem);
    if (command.kind() == MovementCommandKind::interrupt) {
        if (authority_ != ExecutionAuthority::notOwned || observation.owner
            || observation.state.velocity.length() > settings_.velocityTolerance)
            return fail({ExecutionIssue::invalidReceipt});
        phase_ = ExecutionPhase::interrupted;
        recoveryNeeded_ = false;
        coordination_.reset();
        steeringBoundary_.reset();
        return update(ExecutionEvent::interrupted);
    }
    const auto expectedOwner = command.final() ? std::optional<SourceRevision>{}
                                               : std::optional<SourceRevision>{execution_};
    if (observation.owner != expectedOwner)
        return fail({ExecutionIssue::ownership});
    if (!work_.consume(1))
        return fail(movement(MovementStatus::workLimit));
    std::optional<MovementState> reference;
    const auto problem = compare(observation, command.end(), command.phaseFinal(), &reference);
    const bool regionalDeviation = command.kind() == MovementCommandKind::advance
                                   && command.regionalContinuation()
                                   && observation.state != candidate_->request().terminal
                                   && matchesBoundary(observation, command.end());
    if (problem.issue != ExecutionIssue::none) {
        const bool retarget = !command.phaseFinal() && reference
                              && canRetarget(observation, command.end(), *reference);
        if (problem.issue != ExecutionIssue::deviation || command.final()
            || (!retarget
                && (!command.phaseFinal()
                    || (!regionalDeviation && !canRecover(observation, command.end())))))
            return fail(problem);
    }
    // Applied effects retained the owner. A confirmed junction or an opted-in
    // engaged sample may seed preparation on the next explicit proposal.
    recoveryNeeded_ = regionalDeviation || problem.issue == ExecutionIssue::deviation;
    if (settings_.recovery && recoveryNeeded_ && !regionalDeviation)
        recoveryAction_ = RecoveryAction::rejoinPath;
    if (problem_.issue != ExecutionIssue::none)
        return update(ExecutionEvent::failed);
    elapsed_ = command.end();
    if (command.final()) {
        phase_ = ExecutionPhase::completed;
        coordination_.reset();
        steeringBoundary_.reset();
        return update(ExecutionEvent::completed);
    }
    phaseFinished_ = command.phaseFinal();
    if (phaseFinished_ && !movements_)
        coordination_.reset();
    phase_ = interruptRequested_ ? ExecutionPhase::needsInterruption : ExecutionPhase::active;
    return update(command.kind() == MovementCommandKind::begin
                          || command.kind() == MovementCommandKind::transition
                      ? ExecutionEvent::began
                      : ExecutionEvent::advanced);
}
ExecutionUpdate MovementExecution::requestInterruption() noexcept {
    if (terminal(phase_) || interruptRequested_)
        return update(ExecutionEvent::none);
    interruptRequested_ = true;
    if (phase_ == ExecutionPhase::ready)
        phase_ = ExecutionPhase::interrupted;
    else if (phase_ != ExecutionPhase::awaitingReceipt)
        phase_ = ExecutionPhase::needsInterruption;
    return update(ExecutionEvent::interruptionRequested);
}
} // namespace rgn
