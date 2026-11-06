// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/field_observation.h"

namespace rgn {
SteeringFieldResult followVectorField(const SteeringVectorSample& sample,
                                      const SteeringFieldObservation& current,
                                      WorkBudget& work) noexcept {
    const auto status = steering_detail::checkVectorSample(sample, current, work);
    if (status != SteeringStatus::ready)
        return {status, {}};
    // One 3D vector, O(1) work/scratch without allocation or field ownership.
    return steering_detail::fieldVelocity(*sample.velocity, current.epoch.steering);
}
} // namespace rgn
