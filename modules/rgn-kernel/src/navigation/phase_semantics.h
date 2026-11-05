// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_sequence.h>

namespace rgn::detail {
// Two adjacent phases: O(1) metadata/time/storage, excluding host metadata
// callbacks. This structural permission NEVER replaces host model/fence consent.
inline bool editablePhaseVelocity(std::span<const PreparedMovementPhase> phases,
                                  std::size_t index) noexcept {
    if (index >= phases.size() || phases.size() - index < 2)
        return false;
    const auto& a = phases[index];
    const auto& b = phases[index + 1];
    const auto& x = a.candidate.program();
    const auto& y = b.candidate.program();
    return x.initialVelocityChange == Vec3{} && x.terminalVelocityChange == Vec3{}
           && y.initialVelocityChange == Vec3{} && y.terminalVelocityChange == Vec3{}
           && x.contact != MovementContact::takeoffAndLanding && x.contact == y.contact
           && x.extension == y.extension && x.priority == y.priority
           && a.candidate.request().initial.support == a.candidate.request().terminal.support
           && b.candidate.request().initial.support == b.candidate.request().terminal.support
           && a.candidate.request().initial.hostState == a.candidate.request().terminal.hostState
           && b.candidate.request().initial.hostState == b.candidate.request().terminal.hostState;
}
// Pose IDs are defined by the live host/model. An ordinary junction cannot
// carry a retargeted pose between different model instances or revisions.
inline bool editableSteeringPose(std::span<const PreparedMovementPhase> phases,
                                 std::size_t index) noexcept {
    return editablePhaseVelocity(phases, index) && phases[index].model == phases[index + 1].model
           && phases[index].candidate.modelRevision()
                  == phases[index + 1].candidate.modelRevision();
}
// O(1) exact comparisons, no allocation. A fixed event may resolve a different
// impulse delta from an already-tolerated actual initial state. Zero-event
// guides cannot acquire impulses; identical inputs cannot acquire new effects.
inline bool preservesPhaseEvents(const MovementCandidate& guide,
                                 const MovementCandidate& actual) noexcept {
    const auto& x = guide.program();
    const auto& y = actual.program();
    const bool exact = guide.request().initial == actual.request().initial
                       || (x.initialVelocityChange == Vec3{} && x.terminalVelocityChange == Vec3{});
    return (!exact
            || (x.initialVelocityChange == y.initialVelocityChange
                && x.terminalVelocityChange == y.terminalVelocityChange))
           && x.contact == y.contact && x.priority == y.priority && x.extension == y.extension;
}
}
