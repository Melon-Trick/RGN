// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/coordination_permit.h>
#include <cmath>

namespace rgn {
namespace {
using State = CoordinationPermitState;

bool sameObservation(const MovementObservation& a, const MovementObservation& b) noexcept {
    return a.source == b.source && a.body.value == b.body.value && a.version == b.version
           && a.time == b.time && a.state == b.state && a.owner == b.owner;
}

bool within(Vec3 observed, Vec3 expected, double tolerance) noexcept {
    return std::isfinite(tolerance) && tolerance >= 0
           && (observed - expected).length() <= tolerance;
}
} // namespace

MovementStatus CoordinationPermitRegistration::offer(const MovementPhasePermit& permit,
                                                     const MovementObservation& before) noexcept {
    // Fixed-size metadata. O(1) work and storage per registration, regardless
    // of peer count or the number of retired offers. Peer validation is separate.
    if (!identity_ || permit.revision.identity != identity_ || !permit.revision.revision
        || !before.source.identity || !before.source.revision || !before.version
        || !before.body.value || before.body.value != permit.body.value
        || before.version != permit.observationVersion || before.time != permit.sampledAt
        || !std::isfinite(before.time) || !std::isfinite(permit.duration) || permit.duration <= 0)
        return MovementStatus::invalidInput;
    if (permit.revision.revision <= revision_)
        return MovementStatus::stale;
    if (protectedUntil())
        return MovementStatus::refused;
    const auto deadline = before.time + permit.duration;
    if (!std::isfinite(deadline) || deadline <= before.time)
        return MovementStatus::numericRange;
    revision_ = permit.revision.revision;
    observationVersion_ = before.version;
    source_ = before.source;
    body_ = before.body;
    sampledAt_ = before.time;
    duration_ = permit.duration;
    deadline_ = deadline;
    state_ = State::offered;
    return MovementStatus::ready;
}

MovementStatus CoordinationPermitRegistration::revoke(SourceRevision revision) noexcept {
    if (!revision_ || revision != SourceRevision{identity_, revision_})
        return MovementStatus::stale;
    if (state_ == State::offered)
        state_ = State::idle;
    else if (state_ == State::committed)
        state_ = State::retiring;
    return MovementStatus::ready;
}

MovementStatus CoordinationPermitRegistration::commit(const MovementCommand& command,
                                                      const MovementObservation& before,
                                                      WorkBudget& work) noexcept {
    if (!work.consume(1))
        return MovementStatus::workLimit;
    const auto& request = command.candidate().request();
    if (state_ != State::offered || command.coordination() != SourceRevision{identity_, revision_}
        || before.source != source_ || before.body.value != body_.value
        || before.version != observationVersion_ || before.time != sampledAt_
        || !sameObservation(command.before(), before)
        || command.candidate().sourceRevision() != source_ || request.body.value != body_.value
        || request.initial != before.state || request.duration != duration_)
        return MovementStatus::stale;
    if ((command.kind() != MovementCommandKind::begin
         && command.kind() != MovementCommandKind::transition)
        || !command.execution().identity || !command.execution().revision || !command.sequence())
        return MovementStatus::invalidInput;
    execution_ = command.execution();
    firstSequence_ = command.sequence();
    state_ = State::committed;
    return MovementStatus::ready;
}

std::optional<double> CoordinationPermitRegistration::protectedUntil() const noexcept {
    if (state_ == State::committed || state_ == State::retiring)
        return deadline_;
    return {};
}

bool CoordinationPermitRegistration::matches(
    const MovementCommand& command, const MovementObservation& observation) const noexcept {
    return protectedUntil() && command.coordination() == SourceRevision{identity_, revision_}
           && command.execution() == execution_ && command.sequence() >= firstSequence_
           && observation.owner == execution_ && observation.source == source_
           && observation.body.value == body_.value && observation.version > observationVersion_
           && observation.time >= sampledAt_ && observation.time <= deadline_;
}

bool CoordinationPermitRegistration::complete(const MovementCommand& command,
                                              const MovementObservation& observation,
                                              double positionTolerance,
                                              double velocityTolerance) noexcept {
    // Shared physical completion preconditions: every language adapter must
    // delegate here, rather than implement its own release policy. O(1) time
    // and stack; no actuation, callbacks, peer proof or work grant is created.
    if (command.kind() != MovementCommandKind::advance || !command.phaseFinal()
        || observation.version <= command.before().version
        || observation.time < command.before().time || !matches(command, observation)
        || observation.time != deadline_)
        return false;
    const auto& terminal = command.candidate().request().terminal;
    if (!within(observation.state.position, terminal.position, positionTolerance)
        || !within(observation.state.velocity, terminal.velocity, velocityTolerance)
        || observation.state.support != terminal.support
        || observation.state.hostState != terminal.hostState)
        return false;
    state_ = State::idle;
    return true;
}

bool CoordinationPermitRegistration::completeInterruption(
    const MovementCommand& command, const ExecutionReceipt& receipt) noexcept {
    const auto& before = command.before();
    if (command.kind() != MovementCommandKind::interrupt || !matches(command, before)
        || receipt.execution != execution_ || receipt.sequence != command.sequence()
        || receipt.coordination != command.coordination()
        || receipt.regionalRevision != command.regionalRevision()
        || receipt.regionalContinuation != command.regionalContinuation()
        || receipt.steeringBoundary != command.steeringBoundary()
        || receipt.status != ExecutionReceiptStatus::applied
        || receipt.problem.issue != ExecutionIssue::none
        || receipt.problem.movement != MovementStatus::ready
        || receipt.problem.refusal != MovementRefusal::none || !receipt.observation)
        return false;
    const auto& stopped = *receipt.observation;
    if (stopped.source != source_ || stopped.body.value != body_.value || stopped.owner
        || stopped.version <= before.version || !std::isfinite(stopped.time)
        || stopped.time <= before.time || stopped.time > deadline_
        || !stopped.state.position.finite() || stopped.state.velocity != Vec3{})
        return false;
    state_ = State::idle;
    return true;
}
} // namespace rgn
