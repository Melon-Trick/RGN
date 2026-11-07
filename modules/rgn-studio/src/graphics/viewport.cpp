// Adapted from former Studio viewport and render target; licenses/LEGACY_MIT_LICENSE.
#include "viewport.h"
#include "scene/box_geometry.h"
#include "scene/preview.h"
#include "navigation/journey.h"
#include <imgui.h>
#include <sokol_app.h>
#include <sokol_gfx.h>
#include <sokol_log.h>
#include <util/sokol_gl.h>
#include <util/sokol_imgui.h>
#include <stdexcept>
#include <limits>

namespace rgn::studio {
namespace {
class Viewport final : public ViewportRenderer {
public:
    explicit Viewport(ViewportLimits limits) : limits_(limits) {
        if (!limits.valid())
            throw std::invalid_argument("Invalid viewport limits");
        try {
            sgl_desc_t desc{};
            desc.max_vertices = limits.maximumVertices;
            desc.max_commands = limits.maximumCommands;
            desc.context_pool_size = 1;
            desc.pipeline_pool_size = 2; // One context, built-in plus one owned pipeline.
            desc.color_format = SG_PIXELFORMAT_RGBA8;
            desc.depth_format = SG_PIXELFORMAT_DEPTH;
            desc.sample_count = 1;
            desc.logger.func = slog_func;
            sgl_setup(desc);
            initialized_ = true;
            sg_pipeline_desc pipeline{};
            pipeline.depth.compare = SG_COMPAREFUNC_LESS_EQUAL;
            pipeline.depth.write_enabled = true;
            pipeline_ = sgl_make_pipeline(pipeline);
            if (!pipeline_.id || sgl_error().any)
                throw std::runtime_error("Viewport pipeline unavailable");
        } catch (...) {
            release();
            throw;
        }
    }
    ~Viewport() override {
        release();
    }
    bool flipVertical() const noexcept override {
        return sg_query_backend() == SG_BACKEND_GLCORE;
    }
    std::uint64_t render(const PreviewScene& scene,
                         const JourneyView& motion,
                         const CameraMatrices& camera,
                         ViewportSize size,
                         ViewportDisplay display) override {
        if (!admitViewport(size.width, size.height, limits_))
            throw std::length_error("Viewport target limit");
        const auto triangles = scene.triangles();
        const auto* mesh = scene.ground().mesh.get();
        const auto bodyParts = scene.definition().body.parts();
        const auto parts = display.observedBody ? bodyParts : std::span<const Aabb>{};
        constexpr std::size_t verticesPerBox = 36; // Twelve triangles.
        if (limits_.maximumVertices <= 0)
            throw std::length_error("Viewport vertex limit");
        const auto maximumVertices = static_cast<std::size_t>(limits_.maximumVertices);
        const auto companionParts = !motion.companion               ? std::span<const Aabb>{}
                                    : motion.companionParts.empty() ? bodyParts
                                                                    : motion.companionParts;
        const auto maximumParts = maximumVertices / verticesPerBox;
        if (parts.size() > maximumParts || companionParts.size() > maximumParts - parts.size())
            throw std::length_error("Body vertex limit");
        const auto bodyVertices = (parts.size() + companionParts.size()) * verticesPerBox;
        if (triangles.size() > (maximumVertices - bodyVertices) / 3)
            throw std::length_error("Viewport vertex limit");
        std::size_t vertices = triangles.size() * 3 + bodyVertices;
        for (const auto guide :
             {motion.prediction, motion.companionPrediction, motion.closedRegionalGuide}) {
            if (guide.size() > (maximumVertices - vertices) / 2)
                throw std::length_error("Prediction vertex limit");
            vertices += guide.size() * 2;
        }
        constexpr std::size_t markerVertices = 6; // One line along each axis.
        if (motion.steeringTarget) {
            if (markerVertices > maximumVertices - vertices)
                throw std::length_error("Target marker vertex limit");
            vertices += markerVertices;
        }
        if (display.ground) {
            if (mesh
                && mesh->corners().size()
                       > (std::numeric_limits<std::size_t>::max() - vertices) / 2)
                throw std::length_error("Viewport vertex range");
            const auto topology =
                mesh ? mesh->corners().size() * 2 : 24; // Twelve domain-box edges.
            if (topology > static_cast<std::size_t>(limits_.maximumVertices) - vertices)
                throw std::length_error("Topology vertex limit");
            vertices += topology;
        }
        if (vertices > static_cast<std::size_t>(limits_.maximumVertices))
            throw std::length_error("Viewport vertex limit");
        resize(size);
        sgl_defaults();
        sgl_load_pipeline(pipeline_);
        sgl_viewport(0, 0, size.width, size.height, true);
        sgl_scissor_rect(0, 0, size.width, size.height, true);
        sgl_matrix_mode_projection();
        sgl_load_matrix(camera.projection.data());
        sgl_matrix_mode_modelview();
        sgl_load_matrix(camera.view.data());
        const auto vertex = [&](Vec3 p) {
            const auto local = renderPosition(p, camera.origin);
            if (!local)
                throw std::runtime_error("Render coordinate range");
            sgl_v3f((*local)[0], (*local)[1], (*local)[2]);
        };
        sgl_begin_triangles();
        // Fixed three directional face tints communicate shape without adding
        // a lighting/navigation subsystem. All N triangles are submitted once:
        // O(N+P+E+M) time with P body parts, Ground edges and M prediction segments; O(1)
        // temporary, bounded retained buffers. Driver/callback costs excluded.
        for (const auto& t : triangles) {
            const auto normal = cross(t.b - t.a, t.c - t.a).unit();
            const auto shade = normal ? static_cast<float>((normal->y + 1) / 2) : 0;
            sgl_c3f(.22F + .22F * shade, .29F + .24F * shade, .34F + .24F * shade);
            vertex(t.a);
            vertex(t.b);
            vertex(t.c);
        }
        const auto drawBody = [&](const MovementObservation& body,
                                  std::span<const Aabb> shape,
                                  const std::optional<simulation::YawHeading>& yaw) {
            // One observed heading, O(1) per submitted vertex and no shape copy.
            const auto transform = [&](Vec3 p) {
                return (yaw ? yaw->rotate(p) : p) + body.state.position;
            };
            for (const auto& part : shape)
                forBoxTriangle(part, {}, [&](const Triangle& t) {
                    vertex(transform(t.a));
                    vertex(transform(t.b));
                    vertex(transform(t.c));
                });
        };
        sgl_c3f(.2F, .8F, .4F);
        drawBody(motion.observation, parts, motion.observedHeading);
        if (motion.companion) {
            sgl_c3f(1.F, .55F, .16F);
            drawBody(*motion.companion, companionParts, {});
        }
        sgl_end();
        if (!motion.prediction.empty()) {
            constexpr std::array<std::array<float, 3>, 5> colors{{{.3F, .9F, .5F},
                                                                  {1.F, .65F, .15F},
                                                                  {.75F, .4F, 1.F},
                                                                  {1.F, .65F, .15F},
                                                                  {.95F, .45F, .65F}}};
            sgl_begin_lines();
            for (const auto& segment : motion.prediction) {
                const auto color = colors.at(segment.model);
                sgl_c3f(color[0], color[1], color[2]);
                vertex(segment.from);
                vertex(segment.to);
            }
            sgl_end();
        }
        if (!motion.companionPrediction.empty()) {
            sgl_begin_lines();
            sgl_c3f(1.F, .65F, .25F);
            for (const auto& segment : motion.companionPrediction) {
                vertex(segment.from);
                vertex(segment.to);
            }
            sgl_end();
        }
        if (!motion.closedRegionalGuide.empty()) {
            sgl_begin_lines();
            sgl_c3f(.65F, .65F, .65F);
            for (const auto& segment : motion.closedRegionalGuide) {
                vertex(segment.from);
                vertex(segment.to);
            }
            sgl_end();
        }
        if (const auto& target = motion.steeringTarget) {
            const auto radius = target->markerRadius;
            sgl_begin_lines();
            sgl_c3f(.9F, .5F, 1.F);
            for (const Vec3 axis : {Vec3{radius, 0, 0}, Vec3{0, radius, 0}, Vec3{0, 0, radius}}) {
                vertex(target->position - axis);
                vertex(target->position + axis);
            }
            sgl_end();
        }
        if (display.ground) {
            sgl_begin_lines();
            sgl_c3f(.25F, .75F, 1.F);
            if (mesh)
                for (const auto& polygon : mesh->polygons())
                    for (std::size_t i = 0; i < polygon.cornerCount; ++i) {
                        const auto next = (i + 1) % polygon.cornerCount;
                        for (const auto index : {i, next}) {
                            const auto local =
                                mesh->vertices()[mesh->corners()[polygon.firstCorner + index]
                                                     .vertex];
                            const auto world = mesh->frame().toWorld(local);
                            if (!world)
                                throw std::runtime_error("Ground render frame");
                            vertex(*world);
                        }
                    }
            else {
                // Fixed box: 8 vertices/12 edges, O(1) work/storage, no query or
                // per-frame SVO/geometry copy. Driver costs excluded. This shows
                // the closed known domain, never certifies body clearance.
                const auto& definition = scene.definition();
                const auto low = definition.localBounds.minimum() + definition.origin;
                const auto high = definition.localBounds.maximum() + definition.origin;
                const auto corner = [&](unsigned index) {
                    return Vec3{index & 1 ? high.x : low.x,
                                index & 2 ? high.y : low.y,
                                index & 4 ? high.z : low.z};
                };
                for (unsigned i = 0; i < 8; ++i)
                    for (unsigned bit : {1u, 2u, 4u})
                        if (!(i & bit)) {
                            vertex(corner(i));
                            vertex(corner(i | bit));
                        }
            }
            sgl_end();
        }
        if (sgl_error().any)
            throw std::runtime_error("Viewport command/vertex capacity exceeded");
        sg_pass pass{};
        pass.attachments.colors[0] = colorView_;
        pass.attachments.depth_stencil = depthView_;
        pass.action.colors[0].load_action = SG_LOADACTION_CLEAR;
        pass.action.colors[0].store_action = SG_STOREACTION_STORE;
        pass.action.colors[0].clear_value = {.045F, .06F, .085F, 1};
        pass.action.depth.load_action = SG_LOADACTION_CLEAR;
        pass.action.depth.clear_value = 1;
        sg_begin_pass(pass);
        sgl_draw();
        sg_end_pass();
        return simgui_imtextureid(textureView_);
    }

private:
    void releaseTarget() noexcept {
        if (textureView_.id)
            sg_destroy_view(textureView_);
        if (colorView_.id)
            sg_destroy_view(colorView_);
        if (depthView_.id)
            sg_destroy_view(depthView_);
        if (color_.id)
            sg_destroy_image(color_);
        if (depth_.id)
            sg_destroy_image(depth_);
        textureView_ = {};
        colorView_ = {};
        depthView_ = {};
        color_ = {};
        depth_ = {};
        width_ = height_ = 0;
    }
    void release() noexcept {
        releaseTarget();
        if (initialized_) {
            if (pipeline_.id)
                sgl_destroy_pipeline(pipeline_);
            sgl_shutdown();
            initialized_ = false;
        }
    }
    void resize(ViewportSize size) {
        if (size.width == width_ && size.height == height_)
            return;
        releaseTarget();
        sg_image_desc image{};
        image.width = size.width;
        image.height = size.height;
        image.pixel_format = SG_PIXELFORMAT_RGBA8;
        image.sample_count = 1;
        image.usage.color_attachment = true;
        color_ = sg_make_image(image);
        image.usage = {};
        image.usage.depth_stencil_attachment = true;
        image.pixel_format = SG_PIXELFORMAT_DEPTH;
        depth_ = sg_make_image(image);
        if (sg_query_image_state(color_) != SG_RESOURCESTATE_VALID
            || sg_query_image_state(depth_) != SG_RESOURCESTATE_VALID)
            throw std::runtime_error("Viewport attachment allocation failed");
        sg_view_desc view{};
        view.color_attachment.image = color_;
        colorView_ = sg_make_view(view);
        view = {};
        view.depth_stencil_attachment.image = depth_;
        depthView_ = sg_make_view(view);
        view = {};
        view.texture.image = color_;
        textureView_ = sg_make_view(view);
        if (sg_query_view_state(colorView_) != SG_RESOURCESTATE_VALID
            || sg_query_view_state(depthView_) != SG_RESOURCESTATE_VALID
            || sg_query_view_state(textureView_) != SG_RESOURCESTATE_VALID)
            throw std::runtime_error("Viewport views unavailable");
        width_ = size.width;
        height_ = size.height;
    }
    ViewportLimits limits_;
    bool initialized_{};
    sgl_pipeline pipeline_{};
    sg_image color_{}, depth_{};
    sg_view colorView_{}, depthView_{}, textureView_{};
    int width_{}, height_{};
};
}
std::unique_ptr<ViewportRenderer> createViewportRenderer(ViewportLimits limits) {
    return std::make_unique<Viewport>(limits);
}
} // namespace rgn::studio
