// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/surface_plane.h"

namespace rgn {
SteeringSurfaceResult followSurface(const SteeringSurfaceReference& sample,
                                    const SteeringFieldObservation& current,
                                    double signedDistance,
                                    WorkBudget& work) noexcept {
    const auto plane = steering_detail::resolveSurfacePlane(sample, current, work);
    if (plane.status != SteeringStatus::ready)
        return {plane.status, {}};
    if (!std::isfinite(signedDistance))
        return {SteeringStatus::invalidSettings, {}};
    // A single observed plane, O(1) work and local storage, no allocation.
    return steering_detail::surfaceCorrection(plane, signedDistance, current.epoch.steering);
}
} // namespace rgn
