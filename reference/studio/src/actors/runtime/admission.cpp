#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <exception>
#include <optional>
#include <stdexcept>
#include <vector>

#include <rgn_editor/action_session.h>
#include <rgn_editor/actors/dynamics.h>
#include <rgn_editor/actors/runtime/admission.h>

#include "rgn/engine/registry/navigation_motion_model_registry.h"
#include "rgn_editor/actors/definition.h"
#include "rgn_editor/actors/runtime/actor_state.h"
#include "rgn_editor/actors/runtime/observation.h"
namespace rgn_editor {
namespace {
using rgn::motion_detail::identicalFloat;
using rgn::motion_detail::identicalVector;
bool sameReceipt(const std::optional<rgn::NavigationDrivenStepReceipt>& a,
                 const std::optional<rgn::NavigationDrivenStepReceipt>& b) noexcept {
    // Fixed-size fact comparison: O(1) time/space, no allocation, callback or
    // retained state. This preserves the complete observation read-set; it
    // neither certifies contacts nor turns metadata into execution authority.
    return a.has_value() == b.has_value()
           && (!a || (a->origin == b->origin && a->constraint == b->constraint));
}
bool sameControl(const rgn::NavigationMotionControl& a,
                 const rgn::NavigationMotionControl& b) noexcept {
    return identicalFloat(a.throttle, b.throttle) && identicalFloat(a.brake, b.brake)
           && identicalFloat(a.steering, b.steering) && identicalFloat(a.pitch, b.pitch)
           && identicalFloat(a.yaw, b.yaw) && identicalFloat(a.roll, b.roll)
           && identicalFloat(a.lift, b.lift);
}
bool sameMotion(const rgn::NavigationMotionStep& a, const rgn::NavigationMotionStep& b) noexcept {
    const auto& x = a.state;
    const auto& y = b.state;
    return identicalVector(x.transform.translation, y.transform.translation)
           && identicalVector(x.transform.forward, y.transform.forward)
           && identicalVector(x.transform.up, y.transform.up)
           && identicalVector(x.linearVelocity, y.linearVelocity)
           && identicalVector(x.angularVelocity, y.angularVelocity)
           && identicalFloat(x.engineSpeedRadians, y.engineSpeedRadians) && x.gear == y.gear
           && identicalVector(a.linearAcceleration, b.linearAcceleration)
           && identicalVector(a.angularAcceleration, b.angularAcceleration)
           && identicalFloat(a.tractionUsage, b.tractionUsage)
           && identicalFloat(a.rolloverRisk, b.rolloverRisk) && a.stalled == b.stalled;
}
bool sameTargets(const std::vector<rgn::Vec3>& a, const std::vector<rgn::Vec3>& b) noexcept {
    if (a.size() != b.size())
        return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!identicalVector(a[i], b[i]))
            return false;
    return true;
}
} // namespace
ActorObservation captureActorObservation(const ActorState& state) {
    ActorObservation result{state.observedMovement(),
                            state.targets,
                            state.targetIndex,
                            state.completedLegs,
                            state.completedCycles,
                            state.waitRemaining,
                            state.arrived,
                            state.parked,
                            state.formationSlot};
    result.completedActions =
        state.previousActions + (state.actions ? state.actions->completedActions() : 0);
    if (state.model)
        result.dynamics = state.dynamics;
    result.sourceRouteRevision = state.routeRevision;
    return result;
}
bool matchesActorObservation(const ActorState& state, const ActorObservation& observed) noexcept {
    // T retained targets: O(T) exact comparison, O(1) auxiliary space, no allocation,
    // callback or reclamation. Capture remains O(T) time/storage for the copied targets.
    // This is a publication read-set check, not geometric proximity or a forecast;
    // route/model/program changes at the same simulation time must still invalidate it.
    if (!rgn::motion_detail::identicalMovementState(state.observedMovement(), observed.movement)
        || !sameTargets(state.targets, observed.targets)
        || state.targetIndex != observed.targetIndex
        || state.completedLegs != observed.completedLegs
        || state.completedCycles != observed.completedCycles
        || !identicalFloat(state.waitRemaining, observed.waitRemaining)
        || state.arrived != observed.arrived || state.parked != observed.parked
        || state.formationSlot != observed.formationSlot
        || state.routeRevision != observed.sourceRouteRevision
        || state.previousActions + (state.actions ? state.actions->completedActions() : 0)
               != observed.completedActions
        || static_cast<bool>(state.model) != observed.dynamics.has_value())
        return false;
    return !observed.dynamics
           || (sameMotion(state.dynamics.motion, observed.dynamics->motion)
               && sameControl(state.dynamics.control, observed.dynamics->control)
               && state.dynamics.modelSteps == observed.dynamics->modelSteps
               && sameReceipt(state.dynamics.receipt, observed.dynamics->receipt));
}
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
                     const rgn::NavigationMotionModelRegistry* models,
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
} // namespace rgn_editor
