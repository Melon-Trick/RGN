// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/field_observation.h"

namespace rgn {
SteeringFieldResult followSurfaceFlow(const SteeringVectorSample& sample,
                                      const SteeringSurfaceSample& surface,
                                      const SteeringFieldObservation& current,
                                      WorkBudget& work) noexcept {
    const auto vector = steering_detail::checkVectorSample(sample, current, work);
    if (vector != SteeringStatus::ready)
        return {vector, {}};
    const auto status = steering_detail::checkFieldObservation(surface.observed, current, work);
    if (status != SteeringStatus::ready)
        return {status, {}};
    if (!surface.support.value || current.body.state.support != surface.support)
        return {SteeringStatus::incompatibleAxis, {}};
    const auto normal = surface.normal.unit();
    if (!normal)
        return {SteeringStatus::invalidInput, {}};
    // One fixed-dimensional orthogonal projection, O(1) work and scratch.
    // The observed tangent need not persist throughout the physical phase.
    const auto velocity = *sample.velocity;
    return steering_detail::fieldVelocity(velocity - *normal * dot(velocity, *normal),
                                          current.epoch.steering);
}
} // namespace rgn
