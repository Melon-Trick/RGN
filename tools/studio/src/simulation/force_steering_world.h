// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "force_host.h"

namespace rgn::studio::simulation {
// The builder sees the force host's current world. Actuation stays with that
// same host and uses the existing command and receipt path.
class ForceSteeringWorld final : public SteeringMovementWorld {
public:
    explicit ForceSteeringWorld(ForceHost& host) : host_(host) {}
    SourceRevision revision() const noexcept override {
        return host_.scene_.revision();
    }
    Vec3 gravity() const noexcept override {
        return host_.scene_.gravity();
    }
    SourceRevision steeringFrame() const noexcept override {
        return host_.local_ ? host_.local_->frame : SourceRevision{};
    }
    std::optional<SourceRevision> boundaryPermit() const noexcept {
        if (!host_.local_)
            return {};
        return SourceRevision{host_.local_->boundaryIdentity, host_.snapshot().version};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& path,
                               WorkContext& context) override {
        return host_.scene_.validate(candidate, path, context);
    }
    MovementEndpointResult resolveSteering(const SteeringLocomotionInput& input,
                                           WorkContext& context) override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, MovementRefusal::none, {}};
        if (!matches(input.observation))
            return {MovementStatus::stale, MovementRefusal::none, {}};
        if (!host_.local_ || !input.velocity || input.angularVelocity || input.guideEndpoint
            || input.observation.state.hostState != 0)
            return {MovementStatus::unsupported, MovementRefusal::capability, {}};
        const auto& initial = input.observation.state;
        const auto terminal =
            initial.position + (initial.velocity + *input.velocity) * (input.duration / 2);
        if (!terminal.finite() || !input.velocity->finite())
            return {MovementStatus::numericRange, MovementRefusal::none, {}};
        const auto support = host_.support(terminal, *input.velocity);
        if (support != initial.support)
            return {MovementStatus::refused, MovementRefusal::support, {}};
        return {MovementStatus::ready,
                MovementRefusal::none,
                MovementState{terminal, *input.velocity, support, 0}};
    }
    MovementBodyCheck validateSteering(const SteeringLocomotionInput& input,
                                       const MovementCandidate& candidate,
                                       MovementTrajectory& path,
                                       WorkContext& context) override {
        if (!matches(input.observation))
            return checked(MovementStatus::stale);
        const auto first = path.sample(0), last = path.sample(path.duration());
        if (first.status != MovementStatus::ready || last.status != MovementStatus::ready)
            return checked(first.status != MovementStatus::ready ? first.status : last.status);
        const auto acceleration =
            std::max(first.sample.acceleration.length(), last.sample.acceleration.length());
        if (!std::isfinite(acceleration) || acceleration > input.limits.maximumAcceleration)
            return checked(MovementStatus::refused, MovementRefusal::acceleration);
        if (!host_.forceProgram(candidate, first.sample.acceleration, last.sample.acceleration))
            return checked(MovementStatus::unsupported, MovementRefusal::capability);
        return validate(candidate, path, context);
    }
    MovementStatus validateSteeringBoundary(const SteeringLocomotionInput& input,
                                            const MovementCandidate& candidate,
                                            MovementTrajectory& path,
                                            SourceRevision permit,
                                            WorkContext& context) override {
        if (!matches(input.observation) || boundaryPermit() != permit)
            return MovementStatus::stale;
        const auto first = path.sample(0), last = path.sample(path.duration());
        if (first.status != MovementStatus::ready || last.status != MovementStatus::ready)
            return first.status != MovementStatus::ready ? first.status : last.status;
        const auto program =
            host_.forceProgram(candidate, first.sample.acceleration, last.sample.acceleration);
        if (!program)
            return MovementStatus::unsupported;
        // Read-only physical attempt. Diagnostics are scoped to this validation;
        // dispatch computes and retains the proof again under the host budget.
        struct Restore {
            ExecutionProblem& value;
            ExecutionProblem previous;
            ~Restore() {
                value = previous;
            }
        } restore{host_.state_.lastPhysicsProblem, host_.state_.lastPhysicsProblem};
        if (host_.prepareLocalProof(candidate, program->motion, permit, context))
            return MovementStatus::ready;
        const auto status = host_.state_.lastPhysicsProblem.movement;
        return status == MovementStatus::ready ? MovementStatus::invalidInput : status;
    }

private:
    bool matches(const MovementObservation& observation) const noexcept {
        const auto current = host_.snapshot();
        return observation.body.value == current.body.value && observation.source == current.source
               && observation.version == current.version && observation.time == current.time
               && observation.state == current.state && observation.owner == current.owner;
    }
    MovementBodyCheck checked(MovementStatus status,
                              MovementRefusal refusal = MovementRefusal::none) const noexcept {
        return {status, refusal, MovementCoverage::wholeMovement, revision()};
    }
    ForceHost& host_;
};
} // namespace rgn::studio::simulation
