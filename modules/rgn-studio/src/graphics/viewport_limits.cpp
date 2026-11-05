// Original RGN code; see modules/LICENSE.
#include "viewport.h"

namespace rgn::studio {
bool ViewportLimits::valid() const noexcept {
    return maximumDimension > 0 && maximumVertices > 0 && maximumCommands > 0
           && maximumTargetBytes > 0;
}
std::optional<ViewportSize> admitViewport(int width, int height, ViewportLimits limits) noexcept {
    if (!limits.valid() || width <= 0 || height <= 0 || width > limits.maximumDimension
        || height > limits.maximumDimension)
        return {};
    // RGBA8 + DEPTH32F: eight requested attachment bytes per pixel. No mipmaps,
    // MSAA or hidden target scaling. Excludes GPU driver metadata/padding and
    // Sokol's separately bounded command/vertex buffers. Checked O(1), no alloc.
    constexpr std::size_t bytesPerPixel = 8;
    if (static_cast<std::size_t>(width)
        > limits.maximumTargetBytes / bytesPerPixel / static_cast<std::size_t>(height))
        return {};
    return ViewportSize{width,
                        height,
                        static_cast<std::size_t>(width) * static_cast<std::size_t>(height)
                            * bytesPerPixel};
}
} // namespace rgn::studio
