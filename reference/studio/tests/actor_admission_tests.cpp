#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>

#include <rgn_editor/actors/runtime/admission.h>

#include "assertions.h"
#include "rgn/engine/registry/navigation_motion_model_registry.h"
#include "rgn_editor/actors/definition.h"
#include "rgn_editor/actors/dynamics.h"
#include "rgn_editor/actors/runtime/actor_state.h"
#include "rgn_editor/actors/runtime/observation.h"
namespace {
using namespace rgn_editor;
using editor_tests::require;
void observations() {
    ActorState actor;
    ActorObservation observed;
    observed.movement.position = {2, 3, 4};
    observed.movement.velocity = {1, 0, 0};
    observed.movement.forward = {0, 1, 0};
    observed.targets = {{4, 5, 6}, {7, 8, 9}};
    observed.targetIndex = 1;
    observed.completedLegs = 3;
    observed.completedCycles = 2;
    observed.completedActions = 7;
    observed.waitRemaining = .5F;
    observed.formationSlot = 12;
    observed.arrived = observed.parked = true;
    restoreActorObservation(actor, observed);
    require(
        actor.position == observed.movement.position && actor.velocity == observed.movement.velocity
            && actor.dynamics.motion.state.transform.forward == observed.movement.forward
            && actor.targets == observed.targets && actor.targetIndex == 1
            && actor.completedLegs == 3 && actor.completedCycles == 2 && actor.previousActions == 7
            && actor.waitRemaining == .5F && actor.formationSlot == 12,
        "continuation restores motion and program counters");
    require(!actor.arrived && !actor.parked, "terminal flags belong to post-planning admission");
    observed.dynamics.emplace();
    observed.dynamics->motion.state.transform.forward = {-1, 0, 0};
    restoreActorObservation(actor, observed);
    require(actor.dynamics.motion.state.transform.forward == rgn::Vec3{-1, 0, 0},
            "retained model observation overrides the generic movement orientation");
}
void modelAdmission() {
    rgn::NavigationMotionModelRegistry models;
    ActorDefinition definition;
    ActorState actor;
    actor.position = {2, 3, 4};
    actor.dynamics.motion.state.transform.forward = {0, 1, 0};
    admitActorModel(actor, definition, &models, true);
    require(!actor.model && actor.planningFailure.empty()
                && actor.dynamics.motion.state.transform.translation == actor.position
                && actor.dynamics.motion.state.transform.forward == rgn::Vec3{0, 1, 0},
            "kinematic continuation preserves observed orientation");
    admitActorModel(actor, definition, &models, false);
    require(actor.dynamics.motion.state.transform.forward == definition.dynamics.forward,
            "fresh admission uses configured orientation");
    definition.dynamics.kind = DynamicsKind::registered;
    definition.dynamics.modelName = "missing-model";
    actor.runnable = true;
    admitActorModel(actor, definition, &models, false);
    require(!actor.runnable && actor.planningFailure == "dynamics_unavailable"
                && actor.position == rgn::Vec3{2, 3, 4},
            "unknown model refuses execution without moving the actor");
    actor.runnable = true;
    admitActorModel(actor, definition, nullptr, true);
    require(!actor.runnable && actor.status == "Registre dynamique absent",
            "missing registry is explicit");
}
using Mutation = void (*)(ActorState&);
template <std::size_t N>
void mutations(const ActorState& baseline, const std::array<Mutation, N>& changes) {
    const auto captured = captureActorObservation(baseline);
    require(matchesActorObservation(baseline, captured),
            "unchanged complete observation remains current");
    for (const auto change : changes) {
        // ActorState owns execution state and cannot be copied. Restore its observation
        // into a new fixture, then restore the eligibility/model/source metadata explicitly.
        ActorState modified;
        restoreActorObservation(modified, captured);
        modified.model = baseline.model;
        modified.reservation = baseline.reservation;
        modified.arrived = captured.arrived;
        modified.parked = captured.parked;
        modified.routeRevision = captured.sourceRouteRevision;
        require(matchesActorObservation(modified, captured),
                "restored value read-set is identical");
        change(modified);
        require(!matchesActorObservation(modified, captured),
                "changed read-set field invalidates observation");
        require(matchesActorObservation(baseline, captured),
                "comparison cannot modify its captured source");
    }
}
void observationValidity() {
    for (const bool model : {false, true}) {
        ActorState actor;
        actor.reservation.emplace();
        actor.targets = {{4, 5, 6}, {7, 8, 9}};
        actor.routeRevision = 3;
        if (model)
            actor.model = std::make_shared<rgn::GroundVehicleMotionModel>();
        mutations(actor,
                  std::array<Mutation, 7>{
                      [](auto& a) { a.position.x += 1; },
                      [](auto& a) { a.velocity.y += 1; },
                      [](auto& a) { a.acceleration.z += 1; },
                      [](auto& a) { a.dynamics.motion.state.transform.forward = {0, 1, 0}; },
                      [](auto& a) { a.dynamics.motion.state.transform.up = {0, 1, 0}; },
                      [](auto& a) { a.physicalSupport = rgn::NavigationSupportState::supported; },
                      [](auto& a) { a.velocity.x = -0.F; }});
        mutations(actor,
                  std::array<Mutation, 10>{[](auto& a) { a.targets.front().x += 1; },
                                           [](auto& a) { a.targets.pop_back(); },
                                           [](auto& a) { ++a.targetIndex; },
                                           [](auto& a) { ++a.completedLegs; },
                                           [](auto& a) { ++a.completedCycles; },
                                           [](auto& a) { a.waitRemaining += 1; },
                                           [](auto& a) { a.arrived = true; },
                                           [](auto& a) { a.parked = true; },
                                           [](auto& a) { ++a.formationSlot; },
                                           [](auto& a) { ++a.previousActions; }});
        mutations(actor, std::array<Mutation, 1>{[](auto& a) { ++a.routeRevision; }});
        if (!model)
            continue;
        mutations(actor,
                  std::array<Mutation, 11>{
                      [](auto& a) { a.dynamics.motion.state.transform.translation.x += 1; },
                      [](auto& a) { a.dynamics.motion.state.linearVelocity.x += 1; },
                      [](auto& a) { a.dynamics.motion.state.angularVelocity.x += 1; },
                      [](auto& a) { a.dynamics.motion.state.engineSpeedRadians += 1; },
                      [](auto& a) { ++a.dynamics.motion.state.gear; },
                      [](auto& a) { a.dynamics.motion.linearAcceleration.y += 1; },
                      [](auto& a) { a.dynamics.motion.angularAcceleration.y += 1; },
                      [](auto& a) { a.dynamics.motion.tractionUsage += 1; },
                      [](auto& a) { a.dynamics.motion.rolloverRisk += 1; },
                      [](auto& a) { a.dynamics.motion.stalled = true; },
                      [](auto& a) { a.model.reset(); }});
        mutations(actor, std::array<Mutation, 1>{[](auto& a) {
                      a.dynamics.receipt = rgn::NavigationDrivenStepReceipt{
                          rgn::NavigationDrivenStepOrigin::model, std::nullopt};
                  }});
        actor.dynamics.receipt = rgn::NavigationDrivenStepReceipt{
            rgn::NavigationDrivenStepOrigin::model,
            rgn::TrajectoryConstraintStamp{rgn::navigation_domains::volume, 17, 19}};
        mutations(actor,
                  std::array<Mutation, 6>{
                      [](auto& a) { a.dynamics.receipt.reset(); },
                      [](auto& a) {
                          a.dynamics.receipt->origin = rgn::NavigationDrivenStepOrigin::hostParking;
                      },
                      [](auto& a) { a.dynamics.receipt->constraint.reset(); },
                      [](auto& a) {
                          a.dynamics.receipt->constraint->domain = rgn::navigation_domains::ground;
                      },
                      [](auto& a) { ++a.dynamics.receipt->constraint->source; },
                      [](auto& a) { ++a.dynamics.receipt->constraint->revision; }});
        mutations(actor,
                  std::array<Mutation, 8>{[](auto& a) { a.dynamics.control.throttle += 1; },
                                          [](auto& a) { a.dynamics.control.brake += 1; },
                                          [](auto& a) { a.dynamics.control.steering += 1; },
                                          [](auto& a) { a.dynamics.control.pitch += 1; },
                                          [](auto& a) { a.dynamics.control.yaw += 1; },
                                          [](auto& a) { a.dynamics.control.roll += 1; },
                                          [](auto& a) { a.dynamics.control.lift += 1; },
                                          [](auto& a) { ++a.dynamics.modelSteps; }});
    }
    std::cout << "Studio_receipt_read_set mutations=7\n";
    std::cout << "observation_movement=14 program=20 source=2 model=11 actuator=8\n";
}
} // namespace
int main() {
    try {
        observations();
        modelAdmission();
        observationValidity();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
