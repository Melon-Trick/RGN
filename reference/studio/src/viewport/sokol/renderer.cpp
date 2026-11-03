#include <array>
#include <cstddef>
#include <imgui.h>
#include <memory>
#include <sokol_gfx.h>

#include <rgn_editor/viewport/sokol_renderer.h>
#include <util/sokol_gl.h>

#include "render_target.h"
#include "rgn_editor/actors/definition.h"
#include "rgn_editor/rendering/scene_renderer.h"
#include "rgn_editor/rendering/viewport_renderer.h"
namespace rgn_editor {
namespace {
class SokolSink final : public rendering::IRenderSink {
public:
    explicit SokolSink(const std::array<sgl_pipeline, 4>& pipelines) : pipelines_(pipelines) {}
    void pipeline(rendering::Pipeline value) override {
        switch (value) {
            case rendering::Pipeline::opaque:
                sgl_load_pipeline(pipelines_[0]);
                break;
            case rendering::Pipeline::overlay:
                sgl_load_pipeline(pipelines_[1]);
                break;
            case rendering::Pipeline::translucent:
                sgl_load_pipeline(pipelines_[2]);
                break;
            case rendering::Pipeline::translucentOverlay:
                sgl_load_pipeline(pipelines_[3]);
                break;
        }
    }
    void begin(rendering::Primitive value) override {
        switch (value) {
            case rendering::Primitive::triangles:
                sgl_begin_triangles();
                break;
            case rendering::Primitive::lines:
                sgl_begin_lines();
                break;
            case rendering::Primitive::points:
                sgl_begin_points();
                break;
        }
    }
    void end() override {
        sgl_end();
    }
    void color(float r, float g, float b, float a) override {
        sgl_c4f(r, g, b, a);
    }
    void vertex(Vec3 p) override {
        sgl_v3f(p.x, p.y, p.z);
    }
    void pointSize(float value) override {
        sgl_point_size(value);
    }
    void hsvColor(float hue, float saturation, float value) override {
        float r{}, g{}, b{};
        ImGui::ColorConvertHSVtoRGB(hue, saturation, value, r, g, b);
        sgl_c3f(r, g, b);
    }

private:
    const std::array<sgl_pipeline, 4>& pipelines_;
};

struct ViewportResources {
    std::array<sgl_pipeline, 4> pipelines{};
    sgl_context context{};
    RenderTarget target;
};
void initializeSurface(ViewportResources& surface) {
    sgl_context_desc_t context{};
    context.max_vertices = 1'000'000;
    context.max_commands = 4096;
    context.color_format = SG_PIXELFORMAT_RGBA8;
    context.depth_format = SG_PIXELFORMAT_DEPTH;
    context.sample_count = 1;
    surface.context = sgl_make_context(context);
    sgl_set_context(surface.context);
    sg_pipeline_desc pipeline{};
    pipeline.depth.compare = SG_COMPAREFUNC_LESS_EQUAL;
    pipeline.depth.write_enabled = true;
    surface.pipelines[0] = sgl_make_pipeline(pipeline);
    pipeline.depth.compare = SG_COMPAREFUNC_ALWAYS;
    pipeline.depth.write_enabled = false;
    surface.pipelines[1] = sgl_make_pipeline(pipeline);
    pipeline.colors[0].blend.enabled = true;
    pipeline.colors[0].blend.src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA;
    pipeline.colors[0].blend.dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    pipeline.colors[0].blend.src_factor_alpha = SG_BLENDFACTOR_ONE;
    pipeline.colors[0].blend.dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    surface.pipelines[3] = sgl_make_pipeline(pipeline);
    pipeline.depth.compare = SG_COMPAREFUNC_LESS_EQUAL;
    surface.pipelines[2] = sgl_make_pipeline(pipeline);
}
class SokolViewportRenderer final : public rendering::IViewportRenderer {
public:
    SokolViewportRenderer() {
        sgl_desc_t descriptor{};
        descriptor.max_vertices = 1'000'000;
        descriptor.max_commands = 4096;
        descriptor.sample_count = 1;
        descriptor.color_format = SG_PIXELFORMAT_RGBA8;
        descriptor.depth_format = SG_PIXELFORMAT_DEPTH;
        sgl_setup(descriptor);
        for (auto& surface : surfaces_)
            initializeSurface(surface);
    }
    SokolViewportRenderer(const SokolViewportRenderer&) = delete;
    SokolViewportRenderer& operator=(const SokolViewportRenderer&) = delete;
    SokolViewportRenderer(SokolViewportRenderer&&) = delete;
    SokolViewportRenderer& operator=(SokolViewportRenderer&&) = delete;
    ~SokolViewportRenderer() override {
        for (auto& surface : surfaces_)
            surface.target.release();
        for (auto& surface : surfaces_) {
            sgl_set_context(surface.context);
            for (auto pipeline : surface.pipelines)
                sgl_destroy_pipeline(pipeline);
            sgl_destroy_context(surface.context);
        }
        sgl_shutdown();
    }
    rendering::ViewportImage image(std::size_t index, int width, int height) override {
        auto& surface = surfaces_.at(index);
        surface.target.resize(width, height);
        return {surface.target.texture(), sg_query_backend() == SG_BACKEND_GLCORE};
    }
    rendering::RenderStatistics render(std::size_t index,
                                       const rendering::ViewportProjection& projection,
                                       const rendering::ISceneView& scene) override {
        auto& surface = surfaces_.at(index);
        sgl_set_context(surface.context);
        sgl_defaults();
        sgl_viewportf(0, 0, projection.width, projection.height, true);
        sgl_matrix_mode_projection();
        sgl_load_matrix(projection.projection.data());
        sgl_matrix_mode_modelview();
        sgl_load_matrix(projection.view.data());
        SokolSink sink(surface.pipelines);
        const auto result = rendering::drawScene(scene, sink);
        surface.target.begin();
        sgl_draw();
        sg_end_pass();
        return result;
    }

private:
    std::array<ViewportResources, 2> surfaces_;
};
} // namespace
std::unique_ptr<rendering::IViewportRenderer> createSokolViewportRenderer() {
    return std::make_unique<SokolViewportRenderer>();
}
} // namespace rgn_editor
