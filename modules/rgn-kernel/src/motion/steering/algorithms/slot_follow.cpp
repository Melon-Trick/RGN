// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/formation_snapshot.h"

namespace rgn {
namespace {
SteeringOffsetResult resolveMember(const NeighborSource& source,
                                   const SteeringFrameObservation& frame,
                                   SourceRevision formation,
                                   SourceRevision population,
                                   std::size_t count,
                                   std::size_t bodyIndex,
                                   MovementBody body,
                                   FormationEpoch expected,
                                   WorkBudget& work,
                                   auto readSlot) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    const auto status = steering_detail::validateFormationSnapshot(
        source.description(), formation, population, expected);
    if (status != SteeringStatus::ready)
        return {status, {}};
    const auto actors = source.observations();
    if (!body.value || bodyIndex >= actors.size() || count != actors.size())
        return {SteeringStatus::invalidInput, {}};
    const auto& self = actors[bodyIndex].observation;
    if (self.body.value != body.value || self.time != expected.steering.time)
        return {SteeringStatus::staleTarget, {}};

    // O(1) lookup and geometry, independent of the table size. The host
    // shares the table by revision. No search, allocation or retained view.
    return resolveFormationSlot(frame, readSlot(), formation, expected, work);
}
} // namespace

SteeringOffsetResult resolveAssignedFormationSlot(const NeighborSource& source,
                                                  const SteeringFrameObservation& frame,
                                                  FormationAssignments assignments,
                                                  std::size_t bodyIndex,
                                                  MovementBody body,
                                                  FormationEpoch expected,
                                                  WorkBudget& work) noexcept {
    return resolveMember(source,
                         frame,
                         assignments.formation,
                         assignments.population,
                         assignments.slots.size(),
                         bodyIndex,
                         body,
                         expected,
                         work,
                         [&] { return assignments.slots[bodyIndex]; });
}

SteeringOffsetResult resolveAssignedFormationMember(const NeighborSource& source,
                                                    const SteeringFrameObservation& frame,
                                                    FormationMemberAssignment assignment,
                                                    std::size_t bodyIndex,
                                                    MovementBody body,
                                                    FormationEpoch expected,
                                                    WorkBudget& work) noexcept {
    return resolveMember(source,
                         frame,
                         assignment.formation,
                         assignment.population,
                         assignment.count,
                         bodyIndex,
                         body,
                         expected,
                         work,
                         [&] { return assignment.slot; });
}
} // namespace rgn
