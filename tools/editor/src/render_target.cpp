#include <imgui.h>
#include <sokol_app.h>

#include <bts_editor/render_target.h>
#include <util/sokol_imgui.h>
namespace bts_editor {
void RenderTarget::release() {
    if (!color_.id)
        return;
    sg_destroy_view(textureView_);
    sg_destroy_view(colorView_);
    sg_destroy_view(depthView_);
    sg_destroy_image(color_);
    sg_destroy_image(depth_);
    color_ = {};
    depth_ = {};
    width_ = 0;
    height_ = 0;
}
void RenderTarget::resize(int width, int height) {
    if (width == width_ && height == height_)
        return;
    release();
    width_ = width;
    height_ = height;
    sg_image_desc image{};
    image.width = width;
    image.height = height;
    image.pixel_format = SG_PIXELFORMAT_RGBA8;
    image.sample_count = 1;
    image.usage.color_attachment = true;
    color_ = sg_make_image(image);
    image.usage = {};
    image.usage.depth_stencil_attachment = true;
    image.pixel_format = SG_PIXELFORMAT_DEPTH;
    depth_ = sg_make_image(image);
    sg_view_desc view{};
    view.color_attachment.image = color_;
    colorView_ = sg_make_view(view);
    view = {};
    view.depth_stencil_attachment.image = depth_;
    depthView_ = sg_make_view(view);
    view = {};
    view.texture.image = color_;
    textureView_ = sg_make_view(view);
}
void RenderTarget::begin() const {
    sg_pass pass{};
    pass.attachments.colors[0] = colorView_;
    pass.attachments.depth_stencil = depthView_;
    pass.action.colors[0].load_action = SG_LOADACTION_CLEAR;
    pass.action.colors[0].store_action = SG_STOREACTION_STORE;
    pass.action.colors[0].clear_value = {.045F, .06F, .085F, 1};
    pass.action.depth.load_action = SG_LOADACTION_CLEAR;
    pass.action.depth.clear_value = 1;
    sg_begin_pass(pass);
}
ImTextureID RenderTarget::texture() const {
    return simgui_imtextureid(textureView_);
}
} // namespace bts_editor
