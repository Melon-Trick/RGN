// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/formation_snapshot.h"

namespace rgn {
SteeringOffsetResult resolveFormationSlot(const SteeringFrameObservation& frame,
                                          FormationSlot slot,
                                          SourceRevision slotFormation,
                                          FormationEpoch expected,
                                          WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    if (!steering_detail::validFormationEpoch(expected)
        || !steering_detail::validFormationRevision(slotFormation)
        || !steering_detail::validFormationRevision(frame.revision))
        return {SteeringStatus::invalidInput, {}};
    if (slotFormation != expected.formation || frame.revision != expected.formation)
        return {SteeringStatus::staleTarget, {}};
    if (!slot.identity)
        return {SteeringStatus::missingFormationTarget, {}};
    return resolveSteeringOffset(frame, slot.offset, expected.steering, work);
}
} // namespace rgn
