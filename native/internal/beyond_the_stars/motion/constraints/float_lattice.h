#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <limits>
namespace beyond_the_stars::motion_detail {
/// Moves by a bounded number of representable floats, without changing tolerances.
inline float adjacentCoordinate(float value, int offset) noexcept {
    const auto target = offset < 0 ? -std::numeric_limits<float>::infinity()
                                   : std::numeric_limits<float>::infinity();
    for (int step = 0; step < std::abs(offset); ++step)
        value = std::nextafter(value, target);
    return value;
}
/// Arithmetic headroom derived from the actual endpoint lattice, in acceleration units.
inline float roundingAccelerationReserve(Vec3 position, Vec3 velocity, float step) {
    const auto endpoint = position + velocity * step;
    const Vec3 quantum{adjacentCoordinate(endpoint.x, 1) - endpoint.x,
                       adjacentCoordinate(endpoint.y, 1) - endpoint.y,
                       adjacentCoordinate(endpoint.z, 1) - endpoint.z};
    return 4 * quantum.length() / (step * step);
}
/// Visits a finite coordinate lattice in x/y/z order; true stops at the first certificate.
template <class Certificate>
bool visitFloatLattice(Vec3 origin, int extent, Certificate&& certificate) {
    for (int x = -extent; x <= extent; ++x)
        for (int y = -extent; y <= extent; ++y)
            for (int z = -extent; z <= extent; ++z)
                if (certificate(Vec3{adjacentCoordinate(origin.x, x),
                                     adjacentCoordinate(origin.y, y),
                                     adjacentCoordinate(origin.z, z)}))
                    return true;
    return false;
}
/// Search an equally spaced physical neighborhood after the per-component ULP lattice.
/// Different component exponents can otherwise miss a nearby strict certificate: one large
/// component ULP may span hundreds of smaller component ULPs. The original predicate decides
/// every candidate; the numerical repair never enlarges a physical constraint.
template <class Certificate>
bool visitMetricFloatLattice(Vec3 origin, int extent, Certificate&& certificate) {
    if (extent < 0 || extent > (std::numeric_limits<int>::max() - 1) / 2 || !std::isfinite(origin.x)
        || !std::isfinite(origin.y) || !std::isfinite(origin.z))
        return false;
    const auto spacing = [](float value) {
        return std::max(
            std::abs(std::nextafter(value, std::numeric_limits<float>::infinity()) - value),
            std::abs(value - std::nextafter(value, -std::numeric_limits<float>::infinity())));
    };
    const float quantum = std::max({spacing(origin.x), spacing(origin.y), spacing(origin.z)});
    if (!std::isfinite(quantum) || quantum <= 0)
        return false;
    const auto offset = [](int index) { return (index % 2 ? -1 : 1) * ((index + 1) / 2); };
    for (int x = 0; x <= 2 * extent; ++x)
        for (int y = 0; y <= 2 * extent; ++y)
            for (int z = 0; z <= 2 * extent; ++z) {
                const Vec3 shift{static_cast<float>(offset(x)),
                                 static_cast<float>(offset(y)),
                                 static_cast<float>(offset(z))};
                if (certificate(origin + shift * quantum))
                    return true;
            }
    return false;
}
} // namespace beyond_the_stars::motion_detail
