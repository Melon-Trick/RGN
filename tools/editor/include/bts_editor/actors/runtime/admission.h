#pragma once
#include <bts_editor/actors/runtime/actor_state.h>
#include <bts_editor/actors/runtime/observation.h>
namespace bts_editor {
// Restores motion/program observations before planning; leaves arrival/parking
// untouched because route preparation owns those transitions.
void restoreActorObservation(ActorState& state, const ActorObservation& observed);
// Registry is borrowed only for this call. Refusals preserve motion observations,
// make the actor non-runnable and publish the existing dynamics_unavailable code.
void admitActorModel(ActorState& state,
                     const ActorDefinition& definition,
                     const beyond_the_stars::NavigationMotionModelRegistry* models,
                     bool continued);
} // namespace bts_editor
