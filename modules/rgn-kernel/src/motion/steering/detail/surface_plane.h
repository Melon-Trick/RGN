// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "field_observation.h"
#include <rgn/motion/surface_steering.h>

namespace rgn::steering_detail {
struct SurfacePlaneResult {
    SteeringStatus status;
    Vec3 point{}, normal{};
};
inline SurfacePlaneResult resolveSurfacePlane(const SteeringSurfaceReference& sample,
                                              const SteeringFieldObservation& current,
                                              WorkBudget& work) noexcept {
    const auto status = checkFieldObservation(sample.observed, current, work);
    if (status != SteeringStatus::ready)
        return {status};
    if (!sample.plane)
        return {SteeringStatus::missingFieldSample};
    const auto normal = sample.plane->normal.unit();
    if (!normal || !sample.plane->point.finite())
        return {SteeringStatus::invalidInput};
    return {SteeringStatus::ready, sample.plane->point, *normal};
}
inline SteeringSurfaceResult surfaceCorrection(const SurfacePlaneResult& plane,
                                               double signedDistance,
                                               SteeringEpoch epoch) noexcept {
    return {SteeringStatus::ready,
            SteeringPlaneRequest{steeringAlgorithms::maintainPlane,
                                 {plane.point, plane.normal, signedDistance, epoch}}};
}
} // namespace rgn::steering_detail
