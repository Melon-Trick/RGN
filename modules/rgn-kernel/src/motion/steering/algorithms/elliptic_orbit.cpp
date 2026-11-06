// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/orbit_geometry.h"
#include <algorithm>
#include <cmath>

namespace rgn::steering_detail {
namespace {
struct EllipseContour {
    double radius;
    Vec3 inward;
};

// O(1) time and local storage in the two plane coordinates. The ray
// intersects the ellipse once. Scaling both reciprocal axes by their
// minimum avoids squaring length values or forming unbounded reciprocals.
// The resulting gradient is parallel at all positive points on the ray.
// No iterative closest-point solve, allocation or retained state.
std::optional<EllipseContour>
intersectEllipse(const OrbitGeometry& geometry, Vec3 first, const SteeringEllipse& ellipse) {
    const auto second = cross(geometry.normal, first);
    const auto x = dot(geometry.inward, first);
    const auto y = dot(geometry.inward, second);
    if (y == 0)
        return EllipseContour{ellipse.firstRadius, first * std::copysign(1., x)};
    if (x == 0)
        return EllipseContour{ellipse.secondRadius, second * std::copysign(1., y)};

    const auto scale = std::min(ellipse.firstRadius, ellipse.secondRadius);
    const auto firstWeight = scale / ellipse.firstRadius;
    const auto secondWeight = scale / ellipse.secondRadius;
    const Vec3 ray{x * firstWeight, y * secondWeight, 0};
    const auto metric = ray.length();
    if (metric == 0)
        return {};
    const auto radius = scale / metric;
    const auto scaledRay = ray / metric;
    const auto inward =
        (first * (scaledRay.x * firstWeight) + second * (scaledRay.y * secondWeight)).unit();
    if (!std::isfinite(radius) || radius <= 0 || !inward)
        return {};
    return EllipseContour{radius, *inward};
}
}

SteeringStatus
validateEllipticOrbit(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (const auto status = orbitInputs(input, settings); status != SteeringStatus::ready)
        return status;
    if (input.radiusProgram)
        return SteeringStatus::incompatibleAxis;
    if (!input.ellipse || !input.ellipse->firstAxis.finite()
        || !validOrbitRadius(input.ellipse->firstRadius, *settings.range)
        || !validOrbitRadius(input.ellipse->secondRadius, *settings.range))
        return SteeringStatus::invalidInput;
    return orbitInterval(input, settings);
}

SteeringVelocity
ellipticOrbit(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto [status, geometry] = resolveOrbitGeometry(input);
    if (status != SteeringStatus::ready)
        return {status, {}};
    const auto& ellipse = *input.ellipse;
    const auto axis = ellipse.firstAxis.unit();
    const auto first =
        axis ? cross(cross(geometry.normal, *axis), geometry.normal).unit() : std::nullopt;
    if (!first)
        return {SteeringStatus::undefinedDirection, {}};
    if (ellipse.firstRadius == ellipse.secondRadius)
        return orbitVelocity(input,
                             settings,
                             geometry,
                             geometry.inward,
                             geometry.tangent,
                             geometry.radius - ellipse.firstRadius);
    const auto contour = intersectEllipse(geometry, *first, ellipse);
    if (!contour)
        return {SteeringStatus::numericRange, {}};
    const auto tangent = cross(geometry.normal, contour->inward).unit();
    const auto projection = dot(geometry.inward, contour->inward);
    if (!tangent || projection <= 0)
        return {SteeringStatus::numericRange, {}};
    const auto error = (geometry.radius - contour->radius) * projection;
    return orbitVelocity(input, settings, geometry, contour->inward, *tangent, error);
}
} // namespace rgn::steering_detail
