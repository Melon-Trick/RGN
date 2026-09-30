#include <exception>
#include <iostream>

#include <bts_editor/actors/runtime/admission.h>

#include "assertions.h"
#include "beyond_the_stars/engine/registry/navigation_motion_model_registry.h"
#include "bts_editor/actors/definition.h"
#include "bts_editor/actors/dynamics.h"
#include "bts_editor/actors/runtime/actor_state.h"
#include "bts_editor/actors/runtime/observation.h"
namespace {
using namespace bts_editor;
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
    require(actor.dynamics.motion.state.transform.forward == beyond_the_stars::Vec3{-1, 0, 0},
            "retained model observation overrides the generic movement orientation");
}
void modelAdmission() {
    beyond_the_stars::NavigationMotionModelRegistry models;
    ActorDefinition definition;
    ActorState actor;
    actor.position = {2, 3, 4};
    actor.dynamics.motion.state.transform.forward = {0, 1, 0};
    admitActorModel(actor, definition, &models, true);
    require(!actor.model && actor.planningFailure.empty()
                && actor.dynamics.motion.state.transform.translation == actor.position
                && actor.dynamics.motion.state.transform.forward == beyond_the_stars::Vec3{0, 1, 0},
            "kinematic continuation preserves observed orientation");
    admitActorModel(actor, definition, &models, false);
    require(actor.dynamics.motion.state.transform.forward == definition.dynamics.forward,
            "fresh admission uses configured orientation");
    definition.dynamics.kind = DynamicsKind::registered;
    definition.dynamics.modelName = "missing-model";
    actor.runnable = true;
    admitActorModel(actor, definition, &models, false);
    require(!actor.runnable && actor.planningFailure == "dynamics_unavailable"
                && actor.position == beyond_the_stars::Vec3{2, 3, 4},
            "unknown model refuses execution without moving the actor");
    actor.runnable = true;
    admitActorModel(actor, definition, nullptr, true);
    require(!actor.runnable && actor.status == "Registre dynamique absent",
            "missing registry is explicit");
}
} // namespace
int main() {
    try {
        observations();
        modelAdmission();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
