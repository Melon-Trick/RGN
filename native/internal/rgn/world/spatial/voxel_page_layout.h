#pragma once

#include <rgn/world/spatial/spatial_math.h>

#include <cstddef>
#include <cstdint>
#include <limits>

namespace rgn {

struct VoxelPageLayout final {
    static constexpr std::int32_t width = 8;
    static constexpr std::size_t widthSize = 8U;
    static constexpr std::size_t voxelCount = widthSize * widthSize * widthSize;
    // One x-aligned row of the existing 8^3 page fits exactly in one byte.
    using RowMask = std::uint8_t;
    static_assert(widthSize == std::numeric_limits<RowMask>::digits);
    static constexpr RowMask fullRowMask = std::numeric_limits<RowMask>::max();

    [[nodiscard]] static SpatialCode pageCode(Int3 coordinate) noexcept {
        return spatialEncode({coordinate.x / width, coordinate.y / width, coordinate.z / width});
    }

    [[nodiscard]] static std::size_t localIndex(Int3 coordinate) noexcept {
        const auto x = static_cast<std::size_t>(coordinate.x % width);
        const auto y = static_cast<std::size_t>(coordinate.y % width);
        const auto z = static_cast<std::size_t>(coordinate.z % width);
        return x + y * widthSize + z * widthSize * widthSize;
    }

    [[nodiscard]] static Int3 coordinate(SpatialCode code, std::size_t localIndex) noexcept {
        const Int3 page = spatialDecode(code);
        return {page.x * width + static_cast<std::int32_t>(localIndex % widthSize),
                page.y * width + static_cast<std::int32_t>((localIndex / widthSize) % widthSize),
                page.z * width + static_cast<std::int32_t>(localIndex / (widthSize * widthSize))};
    }
};

} // namespace rgn
