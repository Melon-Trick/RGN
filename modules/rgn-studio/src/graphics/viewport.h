// Adapted from former Studio viewport and render target; licenses/LEGACY_MIT_LICENSE.
#pragma once
#include "presentation/camera.h"
#include <memory>
#include <cstdint>

namespace rgn::studio {
class PreviewScene;
struct JourneyView;
struct ViewportLimits {
    int maximumDimension, maximumVertices, maximumCommands;
    std::size_t maximumTargetBytes;
    bool valid() const noexcept;
};
struct ViewportSize {
    int width, height;
    std::size_t bytes;
};
std::optional<ViewportSize> admitViewport(int width, int height, ViewportLimits) noexcept;
// No GPU types in the consumer contract. Construct/release on the window's GPU
// thread between sg_setup/sg_shutdown. An image is borrowed until next resize.
class IViewportRenderer {
public:
    virtual ~IViewportRenderer() = default;
    virtual std::uint64_t render(const PreviewScene&,
                                 const JourneyView&,
                                 const CameraMatrices&,
                                 ViewportSize,
                                 bool showGround) = 0;
    virtual bool flipVertical() const noexcept = 0;
};
std::unique_ptr<IViewportRenderer> createViewportRenderer(ViewportLimits);
} // namespace rgn::studio
