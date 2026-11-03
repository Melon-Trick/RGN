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
    assert(state_ != State::suspended);
    state_ = State::empty;
    actors_.resize(actors.size());
    for (std::size_t i = 0; i < actors.size(); ++i)
        actors_[i].capture(actors[i]);
    state_ = State::prepared;
}
std::span<ActorFramePublication> FramePublication::prepared() noexcept {
    assert(state_ == State::prepared);
    return actors_;
}
void FramePublication::publish(std::span<ActorState> actors) noexcept {
    assert(state_ == State::prepared && actors.size() == actors_.size());
    // M actor slots: O(M) fixed-size exchanges/string swaps, O(1) auxiliary
    // memory, no allocation, callbacks or reclamation. Capture/status preparation
    // pays its own O(M+S) copies/storage for S string bytes before this boundary.
    // This extends the existing owner; it makes no asymptotic or CPU gain claim.
    for (std::size_t i = 0; i < actors.size(); ++i)
        actors_[i].exchange(actors[i]);
    state_ = State::empty;
}
void FramePublication::suspend(std::span<ActorState> actors) noexcept {
    assert(state_ == State::prepared && actors.size() == actors_.size());
    for (std::size_t i = 0; i < actors.size(); ++i)
        actors_[i].exchange(actors[i]);
    state_ = State::suspended;
}
void FramePublication::resume(std::span<ActorState> actors) noexcept {
    if (state_ != State::suspended)
        return;
    state_ = State::prepared;
    publish(actors);
}
} // namespace rgn_editor
