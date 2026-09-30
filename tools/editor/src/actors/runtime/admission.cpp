#include <exception>
#include <stdexcept>

#include <bts_editor/actors/dynamics.h>
#include <bts_editor/actors/runtime/admission.h>

#include "beyond_the_stars/engine/registry/navigation_motion_model_registry.h"
#include "bts_editor/actors/definition.h"
#include "bts_editor/actors/runtime/actor_state.h"
#include "bts_editor/actors/runtime/observation.h"
namespace bts_editor {
void restoreActorObservation(ActorState& state, const ActorObservation& observed) {
    state.position = observed.movement.position;
    state.velocity = observed.movement.velocity;
    state.acceleration = observed.movement.acceleration;
    state.dynamics.motion.state.transform.forward = observed.movement.forward;
    state.dynamics.motion.state.transform.up = observed.movement.up;
    state.physicalSupport = observed.movement.support;
    if (observed.dynamics)
        state.dynamics = *observed.dynamics;
    state.targets = observed.targets;
    state.targetIndex = observed.targetIndex;
    state.completedLegs = observed.completedLegs;
    state.completedCycles = observed.completedCycles;
    state.previousActions = observed.completedActions;
    state.waitRemaining = observed.waitRemaining;
    state.formationSlot = observed.formationSlot;
}
void admitActorModel(ActorState& state,
                     const ActorDefinition& definition,
                     const beyond_the_stars::NavigationMotionModelRegistry* models,
                     bool continued) {
    try {
        if (!models)
            throw std::invalid_argument("Registre dynamique absent");
        state.model = resolveModel(definition.dynamics, *models);
        state.dynamics.motion.state.transform.translation = state.position;
        if (!continued) {
            state.dynamics.motion.state.transform.forward = definition.dynamics.forward;
            state.dynamics.motion.state.transform.up = definition.dynamics.up;
        }
    } catch (const std::exception& error) {
        state.runnable = false;
        state.planningFailure = "dynamics_unavailable";
        state.status = error.what();
    }
}
} // namespace bts_editor
