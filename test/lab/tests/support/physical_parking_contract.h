#pragma once

#include "world_inputs_contract.h"

#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string_view>

namespace rgn::test_lab::test {

// This fixture certifies the convex whole-space chord only. It models neither
// terrain nor contacts; no Ground route or physics certificate is claimed.
class ParkingSpace final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override { return {navigation_domains::volume, 1, 1}; }
    bool contains(Vec3 point) const override { return point.finite(); }
    bool permitsSegment(Vec3 start, Vec3 end, float radius) const override {
        return start.finite() && end.finite() && std::isfinite(radius) && radius >= 0;
    }
};

class ParkingModelInvocation final : public std::runtime_error {
public:
    ParkingModelInvocation() : std::runtime_error("parking fixture has no contact motion model") {}
};

class ParkingForbiddenModel final : public INavigationMotionModel {
public:
    std::string_view name() const noexcept override { return "parking-invocation-witness"; }
    bool valid() const noexcept override { return true; }
    NavigationMotionStep step(const NavigationMotionState&,
                              const NavigationMotionControl&,
                              const NavigationMotionEnvironment&,
                              float) const override {
        throw ParkingModelInvocation{};
    }
};

inline MovementController parkingController(const Scenario& source, Vec3 position, float scale) {
    NavigationAgentProfile profile;
    profile.radius = source.agent.radius;
    profile.height = 2 * (source.agent.radius + source.agent.halfHeight);
    profile.maximumSpeed = 2 * scale;
    profile.maximumAcceleration = source.agent.maximumAcceleration;
    profile.maximumDeceleration = source.agent.maximumAcceleration;
    profile.maximumJerk = 2048 * scale;
    static_cast<void>(profile.domains.allow(navigation_domains::volume));
    MovementControllerSettings settings;
    settings.maximumPredictionSteps = 0; // Isolate this tick, not an anticipatory rollout.
    settings.motionPlan.smoothing.mode = SmoothingMode::linear;
    Path path;
    path.points = {{position}, {position + Vec3{2 * scale, 0, 0}}};
    const auto plan = MotionPlan::buildConstrained(path, std::make_shared<ParkingSpace>(),
                                                  profile.radius, settings.motionPlan);
    MovementController controller{profile, settings};
    requireInputs(controller.setMotionPlan(plan), "parking fixture retains an executable whole-space chord");
    controller.braking(true);
    return controller;
}

inline NavigationDrivenState parkingObservation(const PhysicsWorld& world, Vec3 previous, float dt) {
    const auto actual = world.state();
    NavigationDrivenState result;
    result.motion.state.transform.translation = actual.position;
    result.motion.state.linearVelocity = actual.velocity;
    result.observedAcceleration = (actual.velocity - previous) / dt;
    requireInputs(actual.finite() && result.valid(), "parking reads actual pose, velocity and backward difference");
    return result;
}

struct PhysicalParkingAudit {
    std::size_t disabled{};
    std::size_t captures{};
    std::size_t controlCounterexamples{};
    std::size_t resting{};
    std::size_t wakes{};
    std::size_t compensated{};
};

inline void refusesImplicitParking(MovementController& controller,
                                   const NavigationDrivenState& observed,
                                   float dt,
                                   PhysicalParkingAudit& audit) {
    const auto before = controller.progress();
    NavigationDrivenSettings settings;
    requireInputs(!settings.parkingEnabled, "omitted parking remains an explicit host opt-in");
    bool invoked{};
    try {
        static_cast<void>(driveMovement(controller, ParkingForbiddenModel{}, settings, observed, dt));
    } catch (const ParkingModelInvocation&) {
        invoked = true;
    }
    const auto after = controller.progress();
    requireInputs(invoked && before.status == after.status && before.pathPointIndex == after.pathPointIndex
                      && before.secondsWithoutProgress == after.secondsWithoutProgress
                      && before.referenceRemainingDistance == after.referenceRemainingDistance,
                  "without a parking promise, model failure propagates and controller progress rolls back");
    ++audit.disabled;
}

inline void parkingCaptureCase(const Scenario& source, float scale, PhysicalParkingAudit& audit) {
    const Terrain terrain{source};
    PhysicsWorld world;
    requireInputs(world.initialize(terrain, source, Vec3{0, 0, 3} * scale), "free capture body initialized");
    const Vec3 request{.0625F * scale, 0, 0};
    requireInputs(world.step(request, 0, source.timeStep), "first actual actuator response observed");
    const auto previous = world.state().velocity;
    requireInputs(world.step(request, source.timeStep, source.timeStep), "second actual response observed");
    auto observed = parkingObservation(world, previous, source.timeStep);
    observed.control.throttle = .03125F; // This fixture's signed XYZ servo mapping uses speed 2*scale.
    auto controller = parkingController(source, world.state().position, scale);
    refusesImplicitParking(controller, observed, source.timeStep, audit);
    NavigationDrivenSettings settings;
    settings.parking(true).parkingThresholds(.5F * scale, .5F * scale);
    const auto before = world.state();
    const auto proposed = driveMovement(controller, ParkingForbiddenModel{}, settings, observed, source.timeStep);
    requireInputs(proposed.status == NavigationDrivenStatus::advanced && proposed.modelSteps == 0
                      && proposed.movement.valid && proposed.next.motion.state.linearVelocity == Vec3{}
                      && proposed.next.observedAcceleration != Vec3{}
                      && proposed.next.control.throttle == observed.control.throttle
                      && sameInputState(before, world.state()),
                  "parking capture can be advanced without any model step or physical update");
    ++audit.captures;
    // Deliberate counterexample, not a supported parking implementation. Never
    // copy the proposed pose/velocity or feed it back as an observed body state.
    requireInputs(world.step(Vec3{proposed.next.control.throttle, 0, 0} * (2 * scale),
                             2 * source.timeStep, source.timeStep),
                  "retained control alone is independently executed by the real force servo");
    requireInputs(world.state().velocity != proposed.next.motion.state.linearVelocity
                      && world.state().terrainContacts == 0 && world.state().obstacleContacts == 0,
                  "replaying retained control cannot silently fulfill a full-body parking promise");
    ++audit.controlCounterexamples;
}

inline void parkingRestAndWakeCase(const Scenario& source, float scale, PhysicalParkingAudit& audit) {
    const Terrain terrain{source};
    PhysicsWorld world;
    requireInputs(world.initialize(terrain, source, {0, 0, source.agent.radius + source.agent.halfHeight})
                      && world.allowSleeping(true),
                  "physical floor body explicitly allows solver sleep");
    Vec3 previous;
    for (std::size_t tick = 0; tick < 256; ++tick) {
        previous = world.state().velocity;
        requireInputs(world.step({}, static_cast<float>(tick) * source.timeStep, source.timeStep),
                      "only real zero-request steps establish this finite resting observation");
    }
    const auto resting = world.state();
    const auto observed = parkingObservation(world, previous, source.timeStep);
    requireInputs(!resting.active && resting.velocity == Vec3{} && observed.observedAcceleration == Vec3{},
                  "solver-owned rest is actually observed before the native proposal");
    auto controller = parkingController(source, resting.position, scale);
    NavigationDrivenSettings settings;
    settings.parking(true);
    const auto proposal = driveMovement(controller, ParkingForbiddenModel{}, settings, observed, source.timeStep);
    requireInputs(proposal.status == NavigationDrivenStatus::parked && proposal.modelSteps == 0
                      && proposal.movement.valid && sameInputState(resting, world.state()),
                  "steady parking proposal does not itself advance or stop the physical body");
    NavigationDrivenForecast facts;
    facts.model = std::make_shared<ParkingForbiddenModel>();
    facts.observed = observed;
    requireInputs(!facts.canHold(), "sleep or zero velocity alone never grants a parking capability");
    facts.settings.parking(true);
    requireInputs(facts.canHold(), "the native rest predicate additionally requires the explicit host promise");
    ++audit.resting;
    const Vec3 tiny{std::numeric_limits<float>::epsilon() * scale, 0, 0};
    requireInputs(world.step(tiny, 256 * source.timeStep, source.timeStep)
                      && world.state().active && world.state().finite() && !resting.active,
                  "a representable nonzero request wakes the body without rewriting its old value snapshot");
    ++audit.wakes;
}

inline void compensatedWakeCase(const Scenario& source, float scale, PhysicalParkingAudit& audit) {
    const Terrain terrain{source};
    PhysicsWorld world;
    const Vec3 position = Vec3{0, 0, 3} * scale;
    requireInputs(world.initialize(terrain, source, position) && world.allowSleeping(true),
                  "compensated free body explicitly allows sleep");
    for (std::size_t tick = 0; tick < 64; ++tick) {
        const auto facts = *world.actuationObservation();
        const float attenuation = 1 - facts.linearDamping * source.timeStep;
        const auto request = -facts.worldGravity * (facts.gravityFactor * source.timeStep * attenuation);
        requireInputs(request != Vec3{} && world.step(request, static_cast<float>(tick) * source.timeStep, source.timeStep)
                          && world.state().active,
                      "a gravity-balancing nonzero request remains an activation request");
    }
    const auto actual = world.state();
    const float accuracy = 128 * std::numeric_limits<float>::epsilon() * std::max(1.F, scale);
    requireInputs(actual.terrainContacts == 0 && actual.obstacleContacts == 0
                      && distance(actual.position, position) <= accuracy && actual.velocity.length() <= accuracy,
                  "this finite free-force equilibrium is not contact support or solver sleep");
    ++audit.compensated;
}

inline void physicalParkingContracts() {
    PhysicalParkingAudit audit;
    for (float scale : {.5F, 1.F, 2.F})
        for (float halfHeight : {0.F, .5F})
            for (float dt : {1.F / 128, 1.F / 64, 1.F / 32}) {
                auto source = inputFixture(scale);
                source.agent.halfHeight = halfHeight * scale;
                source.agent.gravityFactor = scale;
                source.timeStep = dt;
                source.obstacle.travelDistance = 0;
                std::cout << "parking_case scale=" << scale << " half_height=" << halfHeight
                          << " dt=" << dt << '\n';
                parkingCaptureCase(source, scale, audit);
                parkingRestAndWakeCase(source, scale, audit);
                compensatedWakeCase(source, scale, audit);
            }
    std::cout << "physical_parking_disabled=" << audit.disabled << " captures=" << audit.captures
              << " retained_control_counterexamples=" << audit.controlCounterexamples
              << " resting=" << audit.resting << " tiny_wakes=" << audit.wakes
              << " compensated_awake=" << audit.compensated << '\n';
    requireInputs(audit.disabled == 18 && audit.captures == 18 && audit.controlCounterexamples == 18
                      && audit.resting == 18 && audit.wakes == 18 && audit.compensated == 18,
                  "all five physical parking/activation boundaries retain their distinct contracts");
}

} // namespace rgn::test_lab::test
