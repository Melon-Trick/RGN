#pragma once
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/actors/runtime/observation.h>
namespace rgn_editor {
// Copies the complete committed movement/program/model observation and its route read-set.
[[nodiscard]] ActorObservation captureActorObservation(const ActorState& state);
// Exact immutable-observation comparison, without allocation or callbacks. Never restores state.
[[nodiscard]] bool matchesActorObservation(const ActorState& state,
                                           const ActorObservation& observed) noexcept;
// Restores motion/program observations before planning; leaves arrival/parking
// untouched because route preparation owns those transitions.
void restoreActorObservation(ActorState& state, const ActorObservation& observed);
// Registry is borrowed only for this call. Refusals preserve motion observations,
// make the actor non-runnable and publish the existing dynamics_unavailable code.
void admitActorModel(ActorState& state,
                     const ActorDefinition& definition,
                     const rgn::NavigationMotionModelRegistry* models,
                     bool continued);
} // namespace rgn_editor
