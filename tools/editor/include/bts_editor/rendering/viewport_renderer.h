#pragma once
#include <cstddef>
#include <cstdint>

#include <bts_editor/geometry/scene_object.h>
#include <bts_editor/rendering/scene_renderer.h>
namespace bts_editor::rendering {
struct ViewportImage {
    std::uint64_t texture{};
    bool flipped{};
};
struct ViewportProjection {
    float width{}, height{};
    const Matrix& view;
    const Matrix& projection;
};
/// Owner-thread graphics lifetime. One backend belongs to one active graphics
/// environment; destroy it before that environment. Image handles remain borrowed
/// until resize/destruction. A draw borrows its source only for that call.
class IViewportRenderer {
public:
    IViewportRenderer() = default;
    IViewportRenderer(const IViewportRenderer&) = delete;
    IViewportRenderer& operator=(const IViewportRenderer&) = delete;
    IViewportRenderer(IViewportRenderer&&) = delete;
    IViewportRenderer& operator=(IViewportRenderer&&) = delete;
    virtual ~IViewportRenderer() = default;
    virtual ViewportImage image(std::size_t index, int width, int height) = 0;
    virtual RenderStatistics
    render(std::size_t index, const ViewportProjection& projection, const ISceneView& scene) = 0;
};
} // namespace bts_editor::rendering
