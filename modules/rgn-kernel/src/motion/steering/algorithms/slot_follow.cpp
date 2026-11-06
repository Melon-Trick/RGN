// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/formation_snapshot.h"

namespace rgn {
SteeringOffsetResult resolveAssignedFormationSlot(const NeighborSource& source,
                                                  const SteeringFrameObservation& frame,
                                                  FormationAssignments assignments,
                                                  std::size_t bodyIndex,
                                                  MovementBody body,
                                                  FormationEpoch expected,
                                                  WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    const auto status = steering_detail::validateFormationSnapshot(
        source.description(), assignments.formation, assignments.population, expected);
    if (status != SteeringStatus::ready)
        return {status, {}};
    const auto actors = source.observations();
    if (!body.value || bodyIndex >= actors.size() || assignments.slots.size() != actors.size())
        return {SteeringStatus::invalidInput, {}};
    const auto& self = actors[bodyIndex].observation;
    if (self.body.value != body.value || self.time != expected.steering.time)
        return {SteeringStatus::staleTarget, {}};

    // O(1) lookup and geometry, independent of the table size. The host
    // shares the table by revision. No search, allocation or retained view.
    return resolveFormationSlot(
        frame, assignments.slots[bodyIndex], assignments.formation, expected, work);
}
} // namespace rgn
