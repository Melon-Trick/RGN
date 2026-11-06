// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "frame_basis.h"
#include "frame_observation.h"
#include "range_correction.h"
#include "response_interval.h"

namespace rgn::steering_detail {
struct OrbitGeometry {
    Vec3 normal, inward, tangent, transport, ellipseAxis;
    double radius, height;
};
struct OrbitGeometryResult {
    SteeringStatus status;
    OrbitGeometry geometry{};
};

inline SteeringStatus orbitInputs(const SteeringInput& input, const SteeringSettings& settings) {
    if (!input.linearPlaneNormal)
        return SteeringStatus::missingPlane;
    return settings.range && settings.tangential && settings.plane
               ? SteeringStatus::ready
               : SteeringStatus::invalidSettings;
}
inline bool validOrbitRadius(double radius, const SteeringRangeSettings& settings) {
    return radius > 0 && radius >= settings.minimumDistance && radius <= settings.maximumDistance;
}
inline SteeringStatus orbitInterval(const SteeringInput& input, const SteeringSettings& settings) {
    return compatibleResponse(input.interval, settings.range->responseTime)
                   && compatibleResponse(input.interval, settings.plane->responseTime)
               ? SteeringStatus::ready
               : SteeringStatus::incompatibleInterval;
}

// Fixed 3D: O(1) time and local storage, no allocation or retained state.
// Cross products in unit coordinates avoid large-coordinate products. The
// projected centerline has no radial direction, even with a height error.
inline OrbitGeometryResult resolveOrbitGeometry(const SteeringInput& input) {
    const auto center = targetOffset(input);
    if (!center)
        return {SteeringStatus::numericRange};
    const auto direction = center->offset.unit();
    if (!direction)
        return {SteeringStatus::undefinedDirection};
    auto normal = *input.linearPlaneNormal;
    auto transport = input.motion ? input.motion->velocity : Vec3{};
    auto ellipseAxis = input.ellipse ? input.ellipse->firstAxis : Vec3{};
    if (const auto* frame = input.orbitFrame) {
        const auto basis = frameBasis(frame->forward, frame->upHint);
        if (!basis)
            return {SteeringStatus::invalidInput};
        const auto worldNormal = basis->transform(normal).unit();
        if (!worldNormal)
            return {SteeringStatus::numericRange};
        normal = *worldNormal;
        // The arm is the observed body offset, including height. Using
        // the projected orbit point would omit part of the rigid transport.
        transport = framePointVelocity(*frame, center->offset * -1);
        if (!transport.finite())
            return {SteeringStatus::numericRange};
        if (input.ellipse) {
            const auto localAxis = ellipseAxis.unit();
            if (!localAxis)
                return {SteeringStatus::undefinedDirection};
            ellipseAxis = basis->transform(*localAxis);
        }
    }
    const auto side = cross(normal, *direction);
    const auto tangent = side.unit();
    if (!tangent)
        return {SteeringStatus::undefinedDirection};
    const auto radial = cross(side, normal) * center->distance;
    const auto radius = radial.length();
    if (!std::isfinite(radius) || radius == 0)
        return {SteeringStatus::numericRange};
    return {SteeringStatus::ready,
            {normal,
             radial / radius,
             *tangent,
             transport,
             ellipseAxis,
             radius,
             dot(*direction, normal) * center->distance}};
}

// One fixed-dimensional composition. Lookup, regulation, avoidance and
// physical validation are accounted for separately.
inline SteeringVelocity orbitVelocity(const SteeringSettings& settings,
                                      const OrbitGeometry& geometry,
                                      Vec3 inward,
                                      Vec3 tangent,
                                      double error,
                                      double expansionSpeed = 0) {
    const auto range = correctedDirection(
        geometry.transport, inward, error, settings.range->responseTime, expansionSpeed);
    if (range.status != SteeringStatus::ready)
        return range;
    const auto velocity = *range.velocity + tangent * settings.tangential->speed
                          + geometry.normal * (geometry.height / settings.plane->responseTime);
    return velocity.finite() ? SteeringVelocity{SteeringStatus::ready, velocity}
                             : SteeringVelocity{SteeringStatus::numericRange, {}};
}
} // namespace rgn::steering_detail
