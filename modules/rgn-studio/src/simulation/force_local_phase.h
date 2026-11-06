// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once

namespace rgn::studio::simulation {
namespace force_detail {
// One clock origin for the nominal phase, finite brake and hold. A query
// needs at most two polynomial bounds and one box union, O(1) local work
// and storage excluding the caller's subdivision and geometry checks.
class LocalForceTrace final : public MovementTrajectory {
public:
    LocalForceTrace(const ForceMotion& nominal,
                    double boundary,
                    const ForceMotion& brake,
                    double braking,
                    double coverage)
        : nominal_(nominal), brake_(brake), boundary_(boundary), braking_(braking),
          coverage_(coverage) {}
    double duration() const noexcept override {
        return coverage_;
    }
    MovementSampleResult sample(double time) override {
        if (time < boundary_)
            return {MovementStatus::ready, nominal_.sample(time)};
        const auto offset = time - boundary_;
        auto state = brake_.sample(std::min(offset, braking_));
        if (offset >= braking_) {
            state.velocity = {};
            state.acceleration = {};
        }
        return {MovementStatus::ready, state};
    }
    MovementBoundsResult bounds(double begin, double end) override {
        using namespace interval_detail;
        std::optional<Aabb> box;
        if (begin <= boundary_) {
            box = nominal_.bounds(begin, std::min(end, boundary_));
            if (!box)
                return {MovementStatus::numericRange, {}};
        }
        if (end >= boundary_) {
            const auto braking = brake_.bounds(std::clamp(down(begin - boundary_), 0., braking_),
                                               std::clamp(up(end - boundary_), 0., braking_));
            if (!braking)
                return {MovementStatus::numericRange, {}};
            if (!box)
                box = braking;
            else {
                const auto low = box->minimum(), high = box->maximum();
                const auto brakeLow = braking->minimum(), brakeHigh = braking->maximum();
                box = Aabb::fromCorners({std::min(low.x, brakeLow.x),
                                         std::min(low.y, brakeLow.y),
                                         std::min(low.z, brakeLow.z)},
                                        {std::max(high.x, brakeHigh.x),
                                         std::max(high.y, brakeHigh.y),
                                         std::max(high.z, brakeHigh.z)});
            }
        }
        return {box ? MovementStatus::ready : MovementStatus::numericRange, box};
    }

private:
    const ForceMotion& nominal_;
    const ForceMotion& brake_;
    double boundary_, braking_, coverage_;
};
} // namespace force_detail

inline std::optional<ForceHost::ForceProgram>
ForceHost::forceProgram(const MovementCandidate& candidate, Vec3 first, Vec3 last) const {
    const auto gravity = scene_.gravity();
    auto initialForce = (first - gravity) * settings_.mass;
    auto terminalForce = (last - gravity) * settings_.mass;
    initialForce.x *= horizontalGain;
    initialForce.z *= horizontalGain;
    terminalForce.x *= horizontalGain;
    terminalForce.z *= horizontalGain;
    const auto& program = candidate.program();
    if (!initialForce.finite() || !terminalForce.finite()
        || initialForce.length() > settings_.maximumForce
        || terminalForce.length() > settings_.maximumForce
        || program.initialVelocityChange.length() > settings_.maximumImpulseSpeed
        || program.terminalVelocityChange.length() > settings_.maximumImpulseSpeed)
        return {};
    const auto& initial = candidate.request().initial;
    return ForceProgram{
        {initial.position,
         initial.velocity + program.initialVelocityChange,
         gravity + initialForce / settings_.mass,
         (terminalForce - initialForce) / (settings_.mass * candidate.request().duration),
         0},
        initialForce};
}

inline std::optional<ForceHost::LocalProof>
ForceHost::prepareLocalProof(const MovementCandidate& candidate,
                             const ForceMotion& nominal,
                             std::optional<SourceRevision> boundary,
                             WorkContext& context) {
    const auto refuse = [&](MovementStatus status, MovementRefusal reason = MovementRefusal::none) {
        state_.lastPhysicsProblem = {ExecutionIssue::movementFailure, status, reason};
        return std::optional<LocalProof>{};
    };
    state_.lastPhysicsProblem = {};
    if (!local_ || !local_->frame.identity || !local_->frame.revision || !local_->boundaryIdentity
        || !std::isfinite(local_->maximumBrakeDuration) || local_->maximumBrakeDuration <= 0
        || !traceGuard_ || !std::isfinite(traceGuard_->holdDuration())
        || traceGuard_->holdDuration() <= 0 || coordination_ || group_
        || settings_.constraint == ForceConstraint::mixedContacts)
        return refuse(MovementStatus::unsupported, MovementRefusal::capability);
    const auto observed = snapshot();
    const auto bounds = traceGuard_->boundsRevision();
    if (!bounds || !bounds->identity || !bounds->revision
        || (boundary && *boundary != SourceRevision{local_->boundaryIdentity, observed.version})
        || candidate.sourceRevision() != observed.source
        || candidate.request().initial != observed.state)
        return refuse(MovementStatus::stale);
    const auto& request = candidate.request();
    const auto& program = candidate.program();
    if (program.initialVelocityChange != Vec3{} || program.terminalVelocityChange != Vec3{}
        || program.contact == MovementContact::takeoffAndLanding)
        return refuse(MovementStatus::unsupported, MovementRefusal::capability);
    const auto last = nominal.sample(request.duration);
    if (!last.position.finite() || !last.velocity.finite())
        return refuse(MovementStatus::numericRange);
    const MovementState endpoint{
        last.position, last.velocity, support(last.position, last.velocity), last.hostState};
    if (endpoint.support != request.terminal.support)
        return refuse(MovementStatus::refused, MovementRefusal::support);
    ForceTrajectory phase(nominal, 0, request.duration);
    if (!checkTrace(phase, &candidate, context))
        return {};
    const auto boundaryTime = body_detail::sumBounds(observed.time, request.duration);
    const auto atBoundary = boundaryTime.lo;
    if (!std::isfinite(atBoundary) || atBoundary <= observed.time || atBoundary != boundaryTime.hi)
        return refuse(MovementStatus::numericRange);
    std::optional<Brake> brake;
    try {
        brake = prepareHeldBrake(endpoint,
                                 atBoundary,
                                 local_->maximumBrakeDuration,
                                 context,
                                 BrakeProof::enclosingPhase);
    } catch (const std::runtime_error&) {
        return {};
    }
    if (!brake)
        return state_.lastPhysicsProblem.issue == ExecutionIssue::none
                   ? refuse(MovementStatus::unsupported, MovementRefusal::coverage)
                   : std::nullopt;
    const auto stopTime = body_detail::sumBounds(atBoundary, brake->duration);
    if (stopTime.lo != stopTime.hi)
        return refuse(MovementStatus::numericRange);
    const auto afterBrake = body_detail::sumBounds(request.duration, brake->duration).hi;
    const auto total = body_detail::sumBounds(afterBrake, traceGuard_->holdDuration()).hi;
    const auto deadline = body_detail::sumBounds(observed.time, total).lo;
    if (!std::isfinite(total) || !std::isfinite(deadline) || total <= afterBrake
        || deadline <= atBoundary)
        return refuse(MovementStatus::numericRange);
    force_detail::LocalForceTrace trace(
        nominal, request.duration, brake->motion, brake->duration, total);
    if (!checkTraceProof([&] { return traceGuard_->verify(observed, trace, context); }, context))
        return {};
    if (traceGuard_->boundsRevision() != bounds || state_.version != observed.version
        || scene_.revision() != observed.source)
        return refuse(MovementStatus::stale);
    return LocalProof{*bounds, observed.time, atBoundary, deadline, observed.version, *brake};
}

inline bool ForceHost::localClockMatches(double begin, double end, bool nominal) const noexcept {
    if (!state_.localProof)
        return false;
    const auto origin = nominal ? state_.localProof->startedAt : state_.localProof->boundary;
    const auto first = body_detail::sumBounds(origin, begin);
    const auto last = body_detail::sumBounds(origin, end);
    const auto clock = state_.clock + (end - begin);
    return first.lo == state_.clock && first.hi == state_.clock && last.lo == clock
           && last.hi == clock;
}

inline bool ForceHost::localProofCurrent(double time) const noexcept {
    return state_.localProof && state_.active && std::isfinite(time)
           && time <= state_.localProof->deadline && state_.localProof->version == state_.version
           && scene_.revision() == state_.active->candidate().sourceRevision()
           && state_.active->model()->revision() == state_.active->candidate().modelRevision()
           && traceGuard_->boundsRevision() == state_.localProof->bounds;
}

inline void ForceHost::continueLocalStop(double step, WorkContext& context) {
    checkPhysical(localProofCurrent(state_.clock),
                  {ExecutionIssue::movementFailure, MovementStatus::stale},
                  "local stopping proof invalid");
    if (state_.elapsed < state_.active->candidate().request().duration) {
        continueForStop(step, context);
        return;
    }
    auto& brake = state_.localProof->brake;
    if (brake.elapsed == 0)
        checkPhysical(state_.body.position == brake.motion.position
                          && state_.body.velocity == brake.motion.velocity,
                      {ExecutionIssue::deviation},
                      "local stopping boundary changed");
    if (brake.elapsed < brake.duration) {
        const auto end = std::min(brake.duration, brake.elapsed + step);
        checkPhysical(end > brake.elapsed
                          && advance(brake.motion, brake.elapsed, end, nullptr, context),
                      state_.lastPhysicsProblem,
                      "local braking tick refused");
        brake.elapsed = end;
        state_.appliedForce = brake.force;
        if (end < brake.duration)
            return;
    }
    checkPhysical(state_.body.velocity.length() <= settings_.settlingSpeedTolerance,
                  {ExecutionIssue::deviation},
                  "local stopping velocity");
    state_.body.velocity = {};
    state_.body.support = support(state_.body.position, {});
    if (settings_.constraint == ForceConstraint::support)
        state_.appliedForce = {};
    completeStop();
}
} // namespace rgn::studio::simulation
