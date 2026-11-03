#pragma once
#include <imgui.h>
#include <sokol_gfx.h>
namespace rgn_editor {
class RenderTarget {
public:
    void resize(int width, int height);
    void release();
    void begin() const;
    [[nodiscard]] ImTextureID texture() const;

private:
    sg_image color_{}, depth_{};
    sg_view colorView_{}, depthView_{}, textureView_{};
    int width_{}, height_{};
};
} // namespace rgn_editor
