#pragma once

#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/velocity_servo.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <optional>

#include "../../src/physics/context.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/velocity_servo_proposal.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::physical_proposal {
inline void sameActuator(const PhysicsActuationObservation& expected,
                         const std::optional<physics_detail::PhysicsLinearBranchSource>& source) {
    requireInputs(source && source->actuator, "linear capture owns the actual actuator packet");
    const auto& actual = *source->actuator;
    requireInputs(actual.velocity == expected.velocity
                      && actual.worldGravity == expected.worldGravity
                      && actual.gravityFactor == expected.gravityFactor
                      && actual.linearDamping == expected.linearDamping
                      && actual.inverseMass == expected.inverseMass
                      && actual.maximumLinearVelocity == expected.maximumLinearVelocity
                      && actual.actuatorMass == expected.actuatorMass
                      && actual.maximumAcceleration == expected.maximumAcceleration
                      && actual.accumulatedForce == expected.accumulatedForce,
                  "assembled actuation packet exactly preserves source facts after replay/source "
                  "destruction");
}
struct Branch {
    physics_detail::PhysicsLinearBranchSource source;
    std::size_t restarts{}, steps{};
    std::optional<physics_detail::PhysicsLinearBranchSource> linearSource() const {
        return source;
    }
    physics_detail::PhysicsBranchFailure restart() {
        ++restarts;
        return physics_detail::PhysicsBranchFailure::none;
    }
    physics_detail::PhysicsBranchStep step(Vec3, float) {
        ++steps;
        return {physics_detail::PhysicsBranchFailure::workLimit, std::nullopt, 0};
    }
};
inline void one(float scale, float sign, float interval) {
    using namespace physics_detail;
    const Vec3 desired{.25F * scale * sign, -.5F * scale, .125F * scale};
    const std::array maps{
        VelocityControlMap{
            {{Vec3{scale, 0, 0}, {}, Vec3{0, scale, 0}, {}, {}, {}, Vec3{0, 0, scale}}}},
        VelocityControlMap{
            {{Vec3{0, -scale, 0}, {}, Vec3{scale, 0, 0}, {}, {}, {}, Vec3{0, 0, scale}}}},
        VelocityControlMap{
            {{Vec3{scale, scale, 0}, Vec3{scale, -scale, 0}, {}, {}, {}, {}, Vec3{0, 0, scale}}}}};
    for (const auto& map : maps) {
        const auto control = map.controlFor(desired);
        requireInputs(control && control->valid() && map.request(*control) == desired,
                      "full-rank diagonal/rotated/redundant maps invert without clipping or "
                      "changed forward requests");
        requireInputs(!map.controlFor({8 * scale, 0, 0}),
                      "out-of-box inverse does not invent control authority");
    }
    VelocityControlMap singular{};
    requireInputs(!singular.controlFor({}),
                  "singular domain explicitly offers no full-row-rank inverse");
    singular.coefficients[0].x = std::numeric_limits<float>::infinity();
    requireInputs(!singular.controlFor(desired), "nonfinite map refuses before numerical solve");
    PhysicsActuationObservation actuator;
    actuator.velocity = {.5F * scale * sign, -.25F * scale, .125F * scale};
    actuator.worldGravity = {0, 0, -9.81F};
    actuator.gravityFactor = scale;
    actuator.linearDamping = .125F;
    actuator.actuatorMass = 3 * scale;
    actuator.inverseMass =
        std::nextafter(1 / actuator.actuatorMass, std::numeric_limits<float>::infinity());
    actuator.maximumAcceleration = 64 * scale;
    actuator.maximumLinearVelocity = 10 * scale;
    actuator.accumulatedForce = {scale, 0, .5F * scale};
    const auto request = proposeServoSourceVelocity(actuator, interval);
    requireInputs(bool(request), "finite free-servo source has an explicit inverse proposal");
    const auto force = prepareVelocityServo(actuator.velocity,
                                            *request,
                                            actuator.linearDamping,
                                            actuator.maximumAcceleration,
                                            actuator.actuatorMass,
                                            interval);
    requireInputs(force.prepared(), "proposed request uses the existing forward force preparation");
    const auto response = (actuator.velocity
                           + (actuator.worldGravity * actuator.gravityFactor
                              + (actuator.accumulatedForce + force.force) * actuator.inverseMass)
                                 * interval)
                          * (1 - actuator.linearDamping * interval);
    // Test-only roundoff bound for this well-conditioned uncapped fixture;
    // production still requires a real replay, never this numerical comparison.
    const float roundoff =
        32 * std::numeric_limits<float>::epsilon() * std::max(1.F, actuator.velocity.length());
    requireInputs(distance(response, actuator.velocity) <= roundoff,
                  "inverse uses actual mass reciprocal, gravity, pending force and damping without "
                  "changing the servo");
    auto invalid = actuator;
    invalid.actuatorMass = 0;
    requireInputs(!proposeServoSourceVelocity(invalid, interval)
                      && !proposeServoSourceVelocity(actuator, 0),
                  "invalid source/interval cannot produce an offer");
    Branch branch;
    branch.source.gravity = actuator.worldGravity;
    branch.source.observation.velocity = actuator.velocity;
    NavigationMotionDriverSettings settings;
    settings.horizon = interval;
    settings.predictionSteps = 1;
    NavigationMotionEnvironment environment;
    environment.gravity = actuator.worldGravity;
    const PhysicsMotionDriverRollout unsupported{branch, maps[0], Vec3{}};
    const motion_detail::MotionDriverRolloutInput oldInput{
        settings, environment, unsupported.sourceState(), interval};
    requireInputs(unsupported.proposeControl(oldInput).status
                      == motion_detail::MotionDriverProposalStatus::unsupported,
                  "legacy captures without actuator facts explicitly lack the proposal capability");
    branch.source.actuator = actuator;
    const PhysicsMotionDriverRollout capable{branch, maps[0], Vec3{}};
    const motion_detail::MotionDriverRolloutInput input{
        settings, environment, capable.sourceState(), interval};
    branch.source.actuator->actuatorMass = 0; // Original producer changes after capture value copy.
    const auto proposal = capable.proposeControl(input);
    requireInputs(
        proposal.status == motion_detail::MotionDriverProposalStatus::available
            && proposal.control.valid() && branch.restarts == 0 && branch.steps == 0,
        "proposal owns captured facts and performs no prediction, restart or application");
}
inline void run() {
    for (float scale : std::array{.5F, 1.F, 2.F})
        for (float sign : std::array{-1.F, 1.F})
            for (float interval : std::array{1.F / 64, 1.F / 32})
                one(scale, sign, interval);
    std::cout << "physical_control_proposal variants=12 categories=5\n";
}
} // namespace rgn::test_lab::test::physical_proposal
