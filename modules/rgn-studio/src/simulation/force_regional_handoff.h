// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "force_host.h"

namespace rgn::studio::simulation {
namespace force_detail {
inline ExecutionProblem regionalProblem(MovementStatus status,
                                        MovementRefusal refusal = MovementRefusal::none) noexcept {
    return {ExecutionIssue::movementFailure, status, refusal};
}
inline bool sameObservation(const MovementObservation& a, const MovementObservation& b) noexcept {
    return a.body.value == b.body.value && a.source == b.source && a.version == b.version
           && a.time == b.time && a.state == b.state && a.owner == b.owner;
}
}

inline bool ForceHost::coordinatedRegional() const noexcept {
    return regional_ && regional_->settings_.mode == ForceRegionalSettings::Mode::coordinatedRest;
}

inline bool ForceHost::regionalAvailable() const noexcept {
    return regional_ && regional_->settings_.permitIdentity
           && std::isfinite(regional_->settings_.maximumBrakeDuration)
           && regional_->settings_.maximumBrakeDuration > 0
           && std::isfinite(regional_->settings_.frontierPositionTolerance)
           && regional_->settings_.frontierPositionTolerance >= 0
           && std::isfinite(regional_->settings_.frontierVelocityTolerance)
           && regional_->settings_.frontierVelocityTolerance >= 0 && !local_ && !group_
           && !traceGuard_ && !playerInput_ && settings_.valid()
           && (coordinatedRegional()
                   ? coordination_ && settings_.constraint == ForceConstraint::freeSpace
                   : !coordination_ && settings_.constraint != ForceConstraint::mixedContacts);
}

inline bool ForceHost::retainsRest(double duration) const noexcept {
    // One exact constant force program, O(1) time and storage. The
    // registration separately checks the live observation and engagement.
    return state_.owner && state_.active && !state_.stop && state_.motion.stationary()
           && settings_.constraint == ForceConstraint::freeSpace && !state_.body.support
           && state_.body.velocity == Vec3{} && state_.body.position == state_.motion.position
           && state_.active->candidate().sourceRevision() == scene_.revision()
           && state_.active->candidate().modelRevision() == state_.active->model()->revision()
           && state_.active->candidate().program().terminalVelocityChange == Vec3{}
           && duration <= state_.active->candidate().request().duration - state_.elapsed;
}

inline ExecutionProblem ForceHost::offerRegionalContinuation(const ForceRegionalPassage& passage,
                                                             WorkContext& context) {
    using force_detail::regionalProblem;
    if (!regionalAvailable())
        return regionalProblem(MovementStatus::unsupported, MovementRefusal::capability);
    if (coordinatedRegional()
        && (passage.frontier.velocity != Vec3{} || passage.frontier.support || protection()))
        return regionalProblem(MovementStatus::refused, MovementRefusal::capability);
    if (passage.permit.identity != regional_->settings_.permitIdentity
        || passage.permit.revision <= regional_->lastPermit_ || !passage.execution.identity
        || !passage.execution.revision || !passage.from.identity || !passage.from.revision
        || !passage.to.identity || !passage.to.revision || passage.from == passage.to
        || !passage.frontier.position.finite() || !passage.frontier.velocity.finite()
        || state_.stop)
        return {ExecutionIssue::invalidInput};
    if (!context.work.consume(1))
        return regionalProblem(MovementStatus::workLimit);
    const auto observed = snapshot();
    const auto current = [&] {
        return regional_->settings_.coverage.current(passage.from)
               && regional_->settings_.coverage.current(passage.to)
               && force_detail::sameObservation(observed, snapshot());
    };
    if (!current())
        return regionalProblem(MovementStatus::stale);
    if (state_.active
        && (state_.owner != passage.execution || state_.active->regionalRevision() != passage.from))
        return {ExecutionIssue::ownership};
    if (regional_->boundary_) {
        const auto& prior = *regional_->boundary_;
        if (prior.from != passage.from || prior.to != passage.to
            || prior.observation.owner != passage.execution || observed.state != passage.frontier)
            return {ExecutionIssue::deviation};
        auto brake = prepareRegionalBrake(observed.state, observed.time, context);
        if (!brake)
            return state_.lastPhysicsProblem;
        if (!current() || passage.permit.revision <= regional_->lastPermit_)
            return regionalProblem(MovementStatus::stale);
        state_.brake = std::move(brake);
        regional_->boundary_ =
            ForceRegionalControl::Boundary{passage.permit, passage.from, passage.to, observed};
    } else if (regional_->offer_) {
        return {ExecutionIssue::invalidInput};
    }
    regional_->offer_ = passage;
    regional_->lastPermit_ = passage.permit.revision;
    return {};
}

inline bool ForceHost::revokeRegionalContinuation(SourceRevision permit) noexcept {
    if (!regional_ || !regional_->offer_ || regional_->offer_->permit != permit)
        return false;
    regional_->offer_.reset();
    return true;
}

inline void ForceHost::clearRegional() noexcept {
    regional_->offer_.reset();
    regional_->boundary_.reset();
}

inline ExecutionProblem
ForceHost::regionalCommandProblem(const MovementCommand& command) const noexcept {
    using force_detail::regionalProblem;
    const auto window = command.regionalRevision();
    const auto token = command.regionalContinuation();
    const auto active = state_.active ? state_.active->regionalRevision() : std::nullopt;
    if (!window && !token && !active)
        return {};
    if (!regionalAvailable())
        return regionalProblem(MovementStatus::unsupported, MovementRefusal::capability);
    if (!window || !regional_->settings_.coverage.current(*window))
        return regionalProblem(MovementStatus::stale);
    const auto observed = snapshot();
    if (!force_detail::sameObservation(command.before(), observed))
        return {ExecutionIssue::staleObservation};
    if (command.kind() == MovementCommandKind::advance && active) {
        const auto start = state_.motion.sample(command.begin());
        if (start.position != observed.state.position || start.velocity != observed.state.velocity)
            return {ExecutionIssue::deviation};
    }
    if (!token)
        return command.kind() == MovementCommandKind::begin
                       || (active == window && !regional_->boundary_)
                   ? ExecutionProblem{}
                   : regionalProblem(MovementStatus::stale);
    if (!regional_->offer_)
        return regionalProblem(MovementStatus::stale);
    const auto& permit = *regional_->offer_;
    if (token != permit.permit || command.execution() != permit.execution || active != permit.from
        || !regional_->settings_.coverage.current(permit.from)
        || !regional_->settings_.coverage.current(permit.to))
        return regionalProblem(MovementStatus::stale);
    if (command.kind() == MovementCommandKind::transition) {
        if (coordinatedRegional() && (!command.coordination() || protection()))
            return regionalProblem(MovementStatus::refused, MovementRefusal::capability);
        if (window != permit.to || !regional_->boundary_ || !state_.brake
            || regional_->boundary_->permit != token
            || !force_detail::sameObservation(regional_->boundary_->observation, observed)
            || command.candidate().request().initial != permit.frontier
            || observed.state != permit.frontier)
            return regionalProblem(MovementStatus::stale);
        return {};
    }
    if (command.kind() != MovementCommandKind::advance || window != permit.from
        || !command.phaseFinal() || command.final() || regional_->boundary_
        || command.candidate().request().terminal != permit.frontier)
        return {ExecutionIssue::invalidInput};
    if (coordinatedRegional() && (command.coordination() || protection()))
        return regionalProblem(MovementStatus::refused, MovementRefusal::capability);
    return {};
}

inline std::optional<ForceHost::Brake>
ForceHost::prepareRegionalBrake(const MovementState& initial, double time, WorkContext& context) {
    state_.lastPhysicsProblem = {};
    try {
        auto brake =
            prepareHeldBrake(initial, time, regional_->settings_.maximumBrakeDuration, context);
        if (!brake && state_.lastPhysicsProblem.issue == ExecutionIssue::none)
            state_.lastPhysicsProblem = force_detail::regionalProblem(MovementStatus::unsupported,
                                                                      MovementRefusal::coverage);
        return brake;
    } catch (const std::bad_alloc&) {
        state_.lastPhysicsProblem =
            force_detail::regionalProblem(MovementStatus::allocationFailure);
    } catch (...) {
        if (state_.lastPhysicsProblem.issue == ExecutionIssue::none)
            state_.lastPhysicsProblem =
                force_detail::regionalProblem(MovementStatus::callbackFailure);
    }
    return {};
}

inline std::optional<ForceHost::Brake> ForceHost::prepareRegionalFrontier(
    const MovementCommand& command, double end, WorkContext& context) {
    using force_detail::regionalProblem;
    const auto& program = command.candidate().program();
    if (program.contact == MovementContact::takeoffAndLanding
        || program.terminalVelocityChange != Vec3{}) {
        state_.lastPhysicsProblem =
            regionalProblem(MovementStatus::unsupported, MovementRefusal::capability);
        return {};
    }
    const auto sample = state_.motion.sample(end);
    const MovementState actual{sample.position,
                               sample.velocity,
                               support(sample.position, sample.velocity),
                               sample.hostState};
    const auto& canonical = command.candidate().request().terminal;
    const auto& settings = regional_->settings_;
    if (coordinatedRegional() && (actual.velocity != Vec3{} || actual.support)) {
        state_.lastPhysicsProblem =
            regionalProblem(MovementStatus::refused, MovementRefusal::velocity);
        return {};
    }
    if (!actual.position.finite() || !actual.velocity.finite()
        || actual.support != canonical.support || actual.hostState != canonical.hostState
        || (actual.position - canonical.position).length() > settings.frontierPositionTolerance
        || (actual.velocity - canonical.velocity).length() > settings.frontierVelocityTolerance) {
        state_.lastPhysicsProblem = {ExecutionIssue::deviation};
        return {};
    }
    const auto time = state_.clock + (end - state_.elapsed);
    if (!std::isfinite(time) || time <= state_.clock) {
        state_.lastPhysicsProblem = regionalProblem(MovementStatus::numericRange);
        return {};
    }
    // One fixed-size frontier/proof slot and O(1) metadata work per command.
    // Only a closing advance or a fresh offer prepares a brake. Geometry,
    // support queries and allocation are charged to the host's existing grant.
    return prepareRegionalBrake(actual, time, context);
}

inline void ForceHost::continueRegionalStop(double step, WorkContext& context) {
    if (!state_.brake || state_.brake->source != scene_.revision()
        || state_.brake->version != state_.version) {
        auto brake = prepareRegionalBrake(state_.body, state_.clock, context);
        checkPhysical(
            bool(brake), state_.lastPhysicsProblem, "regional braking from observation refused");
        state_.brake = std::move(brake);
    }
    if (state_.body.velocity != Vec3{}) {
        brakeStep(step, context);
        if (state_.body.velocity != Vec3{})
            return;
    }
    validateRest(context);
    completeStop();
}
}
