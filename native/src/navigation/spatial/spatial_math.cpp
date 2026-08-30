#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/spatial/spatial_math.h>

#include <cstddef>
#include <cstdint>
#include <optional>

#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wold-style-cast"
    #pragma GCC diagnostic ignored "-Wsign-conversion"
    #pragma GCC diagnostic ignored "-Wundef"
    #if defined(__clang__)
        #pragma GCC diagnostic ignored "-Wimplicit-int-float-conversion"
    #endif
#endif
#include <beyond_the_stars/navigation/spatial/spatial_index.h>
#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic pop
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace beyond_the_stars {

SpatialCode spatialEncode(Int3 coordinate) noexcept {
    if (coordinate.x < 0 || coordinate.y < 0 || coordinate.z < 0)
        return 0;
    return static_cast<SpatialCode>(
        morton3D_64_encode(static_cast<std::uint_fast32_t>(coordinate.x),
                           static_cast<std::uint_fast32_t>(coordinate.y),
                           static_cast<std::uint_fast32_t>(coordinate.z)));
}

Int3 spatialDecode(SpatialCode code) noexcept {
    std::uint_fast32_t x{};
    std::uint_fast32_t y{};
    std::uint_fast32_t z{};
    morton3D_64_decode(code, x, y, z);
    return {
        static_cast<std::int32_t>(x), static_cast<std::int32_t>(y), static_cast<std::int32_t>(z)};
}

Vec3 subNodeOffset(std::uint8_t subNodeIndex, float nodeExtent) noexcept {
    const Int3 coordinate = spatialDecode(static_cast<SpatialCode>(subNodeIndex & 0x07U));
    return {(static_cast<float>(coordinate.x) - 0.5F) * nodeExtent,
            (static_cast<float>(coordinate.y) - 0.5F) * nodeExtent,
            (static_cast<float>(coordinate.z) - 0.5F) * nodeExtent};
}

std::optional<RayBoxIntersection>
rayBoxIntersection(const Aabb& box, Vec3 rayOrigin, Vec3 rayDirection, float rayLength) noexcept {
    if (!box.valid() || !rayOrigin.finite() || !rayDirection.finite() || !std::isfinite(rayLength)
        || rayLength < 0.0F)
        return std::nullopt;
    const float directionLength = rayDirection.length();
    if (!std::isfinite(directionLength) || directionLength <= 1.0e-8F)
        return std::nullopt;
    rayDirection /= directionLength;
    float entry = 0.0F;
    float exit = rayLength;
    const std::array<float, 3> origin{rayOrigin.x, rayOrigin.y, rayOrigin.z};
    const std::array<float, 3> direction{rayDirection.x, rayDirection.y, rayDirection.z};
    const std::array<float, 3> minimum{box.min.x, box.min.y, box.min.z};
    const std::array<float, 3> maximum{box.max.x, box.max.y, box.max.z};
    for (std::size_t axis = 0; axis < 3; ++axis) {
        if (std::abs(direction[axis]) <= 1.0e-8F) {
            if (origin[axis] < minimum[axis] || origin[axis] > maximum[axis])
                return std::nullopt;
            continue;
        }
        const float inverse = 1.0F / direction[axis];
        float first = (minimum[axis] - origin[axis]) * inverse;
        float second = (maximum[axis] - origin[axis]) * inverse;
        if (first > second)
            std::swap(first, second);
        entry = std::max(entry, first);
        exit = std::min(exit, second);
        if (entry > exit)
            return std::nullopt;
    }
    return RayBoxIntersection{entry, exit};
}

float boxDistance(const Aabb& first, const Aabb& second) noexcept {
    const float x = std::max({first.min.x - second.max.x, second.min.x - first.max.x, 0.0F});
    const float y = std::max({first.min.y - second.max.y, second.min.y - first.max.y, 0.0F});
    const float z = std::max({first.min.z - second.max.z, second.min.z - first.max.z, 0.0F});
    return std::sqrt(x * x + y * y + z * z);
}

} // namespace beyond_the_stars
