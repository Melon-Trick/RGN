#pragma once

#include <BeyondTheStars/Navigation/Foundation/SpatialMath.h>

#include <cstddef>
#include <cstdint>

namespace beyond_the_stars {

struct VoxelPageLayout final {
    static constexpr std::int32_t width = 8;
    static constexpr std::size_t voxelCount =
        static_cast<std::size_t>(width * width * width);

    [[nodiscard]] static SpatialCode pageCode(Int3 coordinate) noexcept {
        return spatialEncode({coordinate.x / width,
                              coordinate.y / width,
                              coordinate.z / width});
    }

    [[nodiscard]] static std::size_t localIndex(Int3 coordinate) noexcept {
        const auto x = static_cast<std::size_t>(coordinate.x % width);
        const auto y = static_cast<std::size_t>(coordinate.y % width);
        const auto z = static_cast<std::size_t>(coordinate.z % width);
        return x + y * width + z * width * width;
    }

    [[nodiscard]] static Int3 coordinate(
        SpatialCode code, std::size_t localIndex) noexcept {
        const Int3 page = spatialDecode(code);
        return {
            page.x * width +
                static_cast<std::int32_t>(localIndex % width),
            page.y * width + static_cast<std::int32_t>(
                (localIndex / width) % width),
            page.z * width + static_cast<std::int32_t>(
                localIndex / (width * width))};
    }
};

} // namespace beyond_the_stars
