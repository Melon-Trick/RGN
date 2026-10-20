#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
namespace rgn::motion_detail {
/// Borrowed callback: one temporary coordinate, contextually boolean result;
/// mutable captures and exceptions are supported, and no callable is retained.
template <class Certificate>
concept FloatLatticeCertificate =
    requires(Certificate& certificate, Vec3 point) { static_cast<bool>(certificate(Vec3{point})); };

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
/// Same ordered certificate stream, with each immutable coordinate shifted once.
/// Let n=2E+1 for compile-time radius E. At most n^3 callbacks as before;
/// adjacent-float work falls from O(n^3 E) to O(n E), total O(n^3+nE).
/// Two lazy coordinate rows use O(n) auxiliary stack floats (72 bytes at E=4),
/// plus O(1) loop scalars. No heap allocation or retained storage is introduced.
/// With a stable floating-point environment, the original adjacentCoordinate
/// operations preserve each coordinate bit, including signed zero and boundaries.
/// The first x row initializes every y slot and its first y row every z slot
/// before any later read; an early success or exception exits the whole visit.
/// Lazy first rows preserve early-return/throw order without precomputing unused
/// neighbors. Callback counts, order, first acceptance and exception propagation
/// remain unchanged. Callback/allocation/reclamation costs are separate. For the
/// fixed production E=1/4 bounds this is a constant-factor reduction; the variable
/// radius bound above describes the generic helper, not a larger user horizon.
/// Measurement: test/benchmarks/reports/ground-prediction-gate-20261020/README.md.
template <int Extent, FloatLatticeCertificate Certificate>
bool visitFloatLattice(Vec3 origin, Certificate&& certificate) {
    static_assert(Extent >= 0 && Extent <= (std::numeric_limits<int>::max() - 1) / 2);
    constexpr std::size_t count = 2 * static_cast<std::size_t>(Extent) + 1;
    std::array<float, count> yCoordinates, zCoordinates;
    bool firstX = true;
    for (std::size_t x = 0; x < count; ++x) {
        const float shiftedX = adjacentCoordinate(origin.x, static_cast<int>(x) - Extent);
        bool firstY = true;
        for (std::size_t y = 0; y < count; ++y) {
            if (firstX)
                yCoordinates[y] = adjacentCoordinate(origin.y, static_cast<int>(y) - Extent);
            for (std::size_t z = 0; z < count; ++z) {
                if (firstX && firstY)
                    zCoordinates[z] = adjacentCoordinate(origin.z, static_cast<int>(z) - Extent);
                if (certificate(Vec3{shiftedX, yCoordinates[y], zCoordinates[z]}))
                    return true;
            }
            firstY = false;
        }
        firstX = false;
    }
    return false;
}
/// Search an equally spaced physical neighborhood after the per-component ULP lattice.
/// Different component exponents can otherwise miss a nearby strict certificate: one large
/// component ULP may span hundreds of smaller component ULPs. The original predicate decides
/// every candidate; the numerical repair never enlarges a physical constraint.
template <FloatLatticeCertificate Certificate>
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
} // namespace rgn::motion_detail
