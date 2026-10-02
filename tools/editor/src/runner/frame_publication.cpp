#include <cassert>
#include <cstddef>
#include <span>
#include <utility>

#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/runner/frame_publication.h>

namespace rgn_editor {
void ActorFramePublication::capture(const ActorState& actor) {
    targetIndex = actor.targetIndex;
    completedLegs = actor.completedLegs;
    completedCycles = actor.completedCycles;
    previousActions = actor.previousActions;
    waitRemaining = actor.waitRemaining;
    runnable = actor.runnable;
    arrived = actor.arrived;
    parked = actor.parked;
    status = actor.status;
}
void ActorFramePublication::exchange(ActorState& actor) noexcept {
    std::swap(targetIndex, actor.targetIndex);
    std::swap(completedLegs, actor.completedLegs);
    std::swap(completedCycles, actor.completedCycles);
    std::swap(previousActions, actor.previousActions);
    std::swap(waitRemaining, actor.waitRemaining);
    std::swap(runnable, actor.runnable);
    std::swap(arrived, actor.arrived);
    std::swap(parked, actor.parked);
    status.swap(actor.status);
}
void FramePublication::capture(std::span<const ActorState> actors) {
    assert(!suspended_);
    actors_.resize(actors.size());
    for (std::size_t i = 0; i < actors.size(); ++i)
        actors_[i].capture(actors[i]);
}
void FramePublication::suspend(std::span<ActorState> actors) noexcept {
    assert(!suspended_ && actors.size() == actors_.size());
    for (std::size_t i = 0; i < actors.size(); ++i)
        actors_[i].exchange(actors[i]);
    suspended_ = true;
}
void FramePublication::resume(std::span<ActorState> actors) noexcept {
    if (!suspended_)
        return;
    assert(actors.size() == actors_.size());
    for (std::size_t i = 0; i < actors.size(); ++i)
        actors_[i].exchange(actors[i]);
    suspended_ = false;
}
} // namespace rgn_editor
