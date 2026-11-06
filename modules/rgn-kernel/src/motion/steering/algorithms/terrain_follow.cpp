// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/surface_plane.h"

namespace rgn {
SteeringSurfaceResult followTerrain(const SteeringSurfaceReference& sample,
                                    const SteeringFieldObservation& current,
                                    const TerrainFollowingSettings& settings,
                                    WorkBudget& work) noexcept {
    const auto plane = steering_detail::resolveSurfacePlane(sample, current, work);
    if (plane.status != SteeringStatus::ready)
        return {plane.status, {}};
    const auto elevation = settings.elevationAxis.unit();
    if (!elevation || !std::isfinite(settings.clearance) || settings.clearance < 0
        || !std::isfinite(settings.minimumAlignment) || settings.minimumAlignment <= 0
        || settings.minimumAlignment > 1)
        return {SteeringStatus::invalidSettings, {}};
    const auto alignment = dot(*elevation, plane.normal);
    if (alignment < settings.minimumAlignment)
        return {SteeringStatus::incompatibleAxis, {}};
    // Plane offset = signed axis clearance * cosine. One 3D dot product
    // and scalar conversion, O(1) time and scratch without allocation.
    const auto offset = settings.clearance * alignment;
    if (!std::isfinite(offset))
        return {SteeringStatus::numericRange, {}};
    return steering_detail::surfaceCorrection(plane, offset, current.epoch.steering);
}
} // namespace rgn
