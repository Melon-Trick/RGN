// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/field_observation.h"
#include <rgn/motion/surface_steering.h>

namespace rgn {
SteeringFieldResult climbDirection(const SteeringVectorSample& vector,
                                   const ClimbSupportSample& support,
                                   const SteeringFieldObservation& current,
                                   SourceRevision movement,
                                   WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    if (!steering_detail::validSteeringRevision(movement)
        || (support.movement && !steering_detail::validSteeringRevision(*support.movement)))
        return {SteeringStatus::invalidInput, {}};
    if (!support.movement)
        return {SteeringStatus::incompatibleAxis, {}};
    if (*support.movement != movement)
        return {SteeringStatus::staleTarget, {}};
    // One model authorization and the existing tangent projection, O(1)
    // work/scratch. No grip, contact, or physical motion is inferred here.
    return followSurfaceFlow(vector, support.surface, current, work);
}
} // namespace rgn
