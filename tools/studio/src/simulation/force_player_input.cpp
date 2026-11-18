// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "force_host.h"

namespace rgn::studio::simulation {
namespace {
constexpr ExecutionProblem unsupportedPlayerMovement{
    ExecutionIssue::movementFailure, MovementStatus::unsupported, MovementRefusal::capability};
} // namespace

ExecutionProblem ForceHost::playerCapability(const MovementCommand& command) const noexcept {
    const auto& settings = playerInput_->settings();
    if (!settings.valid())
        return {ExecutionIssue::invalidSettings};
    const auto& program = command.candidate().program();
    if (settings_.constraint != ForceConstraint::support || settings.up.unit() != Vec3{0, 1, 0}
        || program.contact != MovementContact::continuousSupport
        || program.initialVelocityChange != Vec3{} || program.terminalVelocityChange != Vec3{}
        || coordination_ || traceGuard_ || local_ || command.coordination())
        return unsupportedPlayerMovement;
    return {};
}

bool ForceHost::advancePlayer(const MovementCommand& command, double end, WorkContext& context) {
    const auto reject = [&](ExecutionProblem problem) {
        state_.lastPhysicsProblem = problem;
        return false;
    };
    if (!context.work.consume(1))
        return reject({ExecutionIssue::movementFailure, MovementStatus::workLimit});
    const auto& request = command.candidate().request();
    const auto desired = request.terminal.position - request.initial.position;
    const auto input = playerInput_->resolve(desired, command.before());
    switch (input.status) {
        case PlayerInputStatus::staleView:
            return reject({ExecutionIssue::staleObservation});
        case PlayerInputStatus::invalidView:
        case PlayerInputStatus::invalidInput:
            return reject({ExecutionIssue::invalidInput});
        case PlayerInputStatus::invalidSettings:
            return reject({ExecutionIssue::invalidSettings});
        case PlayerInputStatus::neutral:
            if (desired != Vec3{} || !state_.motion.stationary() || state_.body.velocity != Vec3{})
                return reject(unsupportedPlayerMovement);
            break;
        case PlayerInputStatus::ready:
            break;
    }

    // Only longitudinal motion is modeled by this host. The direction comes
    // from the decoded keys, and the prepared acceleration curve supplies
    // signed drive/braking. A lateral correction would be a different program.
    // Fixed three-dimensional vectors: O(1) setup and no allocations, excluding
    // the existing continuous validation, geometry and receipt costs.
    const auto tolerance = playerInput_->settings().maximumAxisError;
    const auto aligned = [&](Vec3 vector) {
        if (vector == Vec3{})
            return true;
        const auto direction = vector.unit();
        return direction && cross(*direction, input.direction).length() <= tolerance;
    };
    const auto nominal = state_.motion.sample(state_.elapsed);
    if (!aligned(desired) || !aligned(state_.body.velocity) || !aligned(nominal.acceleration)
        || !aligned(state_.motion.jerk))
        return reject(unsupportedPlayerMovement);

    const auto alongKeys = [&](Vec3 vector) {
        return input.direction * dot(vector, input.direction);
    };
    const ForceMotion actual{state_.body.position,
                             state_.body.velocity,
                             alongKeys(nominal.acceleration),
                             alongKeys(state_.motion.jerk),
                             state_.elapsed};
    if (!advance(actual, state_.elapsed, end, &command.candidate(), context, &command))
        return false;
    state_.playerKeys = input.keys;
    return true;
}
} // namespace rgn::studio::simulation
