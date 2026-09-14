#include <beyond_the_stars/navigation/foundation/math_constants.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <imgui.h>
#include <sokol_gfx.h>
#include <string>

#include <bts_editor/application.h>
#include <bts_editor/render_target.h>
#include <util/sokol_gl.h>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "bts_editor/document.h"

namespace bts_editor {
namespace {
std::array<sgl_pipeline, 2> opaque{}, overlay{};
std::array<sgl_context, 2> contexts;
std::array<RenderTarget, 2> targets;
constexpr float fieldOfView = .8F;
void vertex(Vec3 p) {
    sgl_v3f(p.x, p.y, p.z);
}
void color(Layer layer) {
    const auto& c = layerDefinitions[static_cast<std::size_t>(layer)].color;
    sgl_c3f(c[0], c[1], c[2]);
}
void line(Vec3 a, Vec3 b) {
    vertex(a);
    vertex(b);
}
void box(Aabb bounds) {
    const auto a = bounds.min, b = bounds.max;
    const std::array<Vec3, 8> corners{{a,
                                       {b.x, a.y, a.z},
                                       {b.x, b.y, a.z},
                                       {a.x, b.y, a.z},
                                       {a.x, a.y, b.z},
                                       {b.x, a.y, b.z},
                                       b,
                                       {a.x, b.y, b.z}}};
    for (std::size_t i = 0; i < 4; ++i) {
        line(corners[i], corners[(i + 1) % 4]);
        line(corners[i + 4], corners[(i + 1) % 4 + 4]);
        line(corners[i], corners[i + 4]);
    }
}
void ring(Vec3 p, float radius) {
    for (int i = 0; i < 32; ++i) {
        const float a = beyond_the_stars::math::tau * static_cast<float>(i) / 32.F;
        const float b = beyond_the_stars::math::tau * static_cast<float>(i + 1) / 32.F;
        line(p + Vec3{std::cos(a) * radius, std::sin(a) * radius, 0},
             p + Vec3{std::cos(b) * radius, std::sin(b) * radius, 0});
    }
}
void actorColor(std::size_t i) {
    const auto hue = std::fmod(static_cast<float>(i) * .618034F + .1F, 1.F);
    float r{}, g{}, b{};
    ImGui::ColorConvertHSVtoRGB(hue, .75F, 1, r, g, b);
    sgl_c3f(r, g, b);
}
void drawScene(Application& app, bool terrainEditor) {
    const auto& d = app.document;
    auto view = d.view;
    if (terrainEditor) {
        view.visible.fill(false);
        view.visible[static_cast<std::size_t>(Layer::terrain)] = true;
        view.visible[static_cast<std::size_t>(Layer::wireframe)] = true;
    }
    app.renderedVertices = 0;
    app.hiddenPrimitives = 0;
    const auto budget = [&](std::size_t vertices) {
        if (app.renderedVertices + vertices > view.maximumPrimitives * 3) {
            ++app.hiddenPrimitives;
            return false;
        }
        app.renderedVertices += vertices;
        return true;
    };
    sgl_load_pipeline(opaque[terrainEditor ? 1U : 0U]);
    if (view.show(Layer::terrain)) {
        sgl_begin_triangles();
        for (const auto& t : d.triangles)
            if (budget(3)) {
                const float light =
                    .45F
                    + .55F * std::abs(beyond_the_stars::dot(t.normal(), Vec3{.3F, -.4F, .866F}));
                const auto c = layerDefinitions[0].color;
                sgl_c3f(c[0] * light, c[1] * light, c[2] * light);
                vertex(t.a);
                vertex(t.b);
                vertex(t.c);
            }
        sgl_end();
    }
    if (view.xray)
        sgl_load_pipeline(overlay[terrainEditor ? 1U : 0U]);
    sgl_begin_lines();
    const Vec3 lift{0, 0, std::max(.003F, d.ground.cellHeight * .12F)};
    if (view.show(Layer::wireframe)) {
        color(Layer::wireframe);
        for (const auto& t : d.triangles)
            if (budget(6)) {
                line(t.a + lift, t.b + lift);
                line(t.b + lift, t.c + lift);
                line(t.c + lift, t.a + lift);
            }
    }
    if (view.show(Layer::bounds) && budget(24)) {
        color(Layer::bounds);
        box(d.bounds());
    }
    if (app.runner.current(d)) {
        const auto& debug = app.runner.groundDebug();
        if (view.show(Layer::navmesh)) {
            color(Layer::navmesh);
            for (const auto& polygon : debug.polygons)
                if (budget(polygon.vertexCount * 2))
                    for (std::size_t i = 0; i < polygon.vertexCount; ++i)
                        line(polygon.vertices[i] + lift,
                             polygon.vertices[(i + 1) % polygon.vertexCount] + lift);
        }
        if (view.show(Layer::tiles)) {
            color(Layer::tiles);
            for (const auto& tile : debug.tiles)
                if (budget(24))
                    box(tile.bounds);
        }
        if (view.show(Layer::links)) {
            color(Layer::links);
            for (const auto& link : debug.links)
                if (budget(2))
                    line(link.start + lift, link.end + lift);
        }
        if (view.show(Layer::voxels) && app.runner.volume()) {
            color(Layer::voxels);
            for (const auto voxel : app.runner.voxels())
                if (budget(24))
                    box(app.runner.volume()->voxelBounds(voxel));
        }
        for (std::size_t i = 0; i < app.runner.actors().size(); ++i) {
            if (view.selectedActorOnly && static_cast<int>(i) != view.selectedActor)
                continue;
            const auto& a = app.runner.actors()[i];
            if (!d.actors[i].enabled)
                continue;
            actorColor(i);
            if (view.show(Layer::path))
                for (std::size_t j = 1; j < a.route.path.points.size(); ++j)
                    if (budget(2))
                        line(a.route.path.points[j - 1].position + lift * 2,
                             a.route.path.points[j].position + lift * 2);
            if (view.show(Layer::trails))
                for (std::size_t j = 1; j < a.trail.size(); ++j)
                    if (budget(2))
                        line(a.trail[j - 1] + lift * 3, a.trail[j] + lift * 3);
            if (view.show(Layer::actors) && budget(88)) {
                const float r = d.actors[i].profile.radius;
                box({a.position + Vec3{-r, -r, 0},
                     a.position + Vec3{r, r, d.actors[i].profile.height}});
                ring(d.actors[i].goal + lift, r * 1.4F);
            }
            if (view.show(Layer::velocity) && budget(2)) {
                color(Layer::velocity);
                line(a.position + lift, a.position + lift + a.velocity);
            }
            if (view.show(Layer::avoidance) && budget(64)) {
                color(Layer::avoidance);
                ring(a.position + lift,
                     beyond_the_stars::AvoidanceAgentSettings{}.neighbourDistance);
            }
            if (view.show(Layer::corridor)) {
                color(Layer::corridor);
                for (const auto& span : a.route.path.topology) {
                    if (!span.geometry.snapshot)
                        continue;
                    const auto& vertices = span.geometry.snapshot->vertices;
                    for (const auto& triangle : span.geometry.triangles())
                        if (budget(6))
                            for (std::size_t j = 0; j < 3; ++j)
                                line(vertices[triangle[j]] + lift,
                                     vertices[triangle[(j + 1) % 3]] + lift);
                }
            }
        }
    }
    sgl_end();
    if (view.show(Layer::vertices)) {
        color(Layer::vertices);
        sgl_point_size(3);
        sgl_begin_points();
        for (const auto& t : d.triangles)
            if (budget(3)) {
                vertex(t.a + lift);
                vertex(t.b + lift);
                vertex(t.c + lift);
            }
        sgl_end();
    }
}
} // namespace
void Camera::frame(Aabb bounds) {
    target = bounds.center();
    distance = std::max(bounds.size().length() * 1.2F, .01F);
}
Vec3 Camera::eye() const {
    return target
           + Vec3{std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch), std::sin(pitch)}
                 * distance;
}
void initializeRenderer() {
    sgl_desc_t descriptor{};
    descriptor.max_vertices = 1'000'000;
    descriptor.max_commands = 4096;
    descriptor.sample_count = 1;
    descriptor.color_format = SG_PIXELFORMAT_RGBA8;
    descriptor.depth_format = SG_PIXELFORMAT_DEPTH;
    sgl_setup(descriptor);
    for (std::size_t i = 0; i < contexts.size(); ++i) {
        sgl_context_desc_t context{};
        context.max_vertices = 1'000'000;
        context.max_commands = 4096;
        context.color_format = SG_PIXELFORMAT_RGBA8;
        context.depth_format = SG_PIXELFORMAT_DEPTH;
        context.sample_count = 1;
        contexts[i] = sgl_make_context(context);
        sgl_set_context(contexts[i]);
        sg_pipeline_desc pipeline{};
        pipeline.depth.compare = SG_COMPAREFUNC_LESS_EQUAL;
        pipeline.depth.write_enabled = true;
        opaque[i] = sgl_make_pipeline(pipeline);
        pipeline.depth.compare = SG_COMPAREFUNC_ALWAYS;
        pipeline.depth.write_enabled = false;
        overlay[i] = sgl_make_pipeline(pipeline);
    }
}
void shutdownRenderer() {
    for (auto& target : targets)
        target.release();
    for (std::size_t i = 0; i < contexts.size(); ++i) {
        sgl_set_context(contexts[i]);
        sgl_destroy_pipeline(opaque[i]);
        sgl_destroy_pipeline(overlay[i]);
        sgl_destroy_context(contexts[i]);
    }
    sgl_shutdown();
}
void drawViewport(Application& app, bool terrainEditor) {
    ImGui::Begin(
        terrainEditor ? "Edition terrain" : "Vue 3D",
        nullptr,
        static_cast<ImGuiWindowFlags>(static_cast<unsigned>(ImGuiWindowFlags_NoBackground)
                                      | static_cast<unsigned>(ImGuiWindowFlags_NoScrollbar)
                                      | static_cast<unsigned>(ImGuiWindowFlags_NoScrollWithMouse)));
    auto& camera = terrainEditor ? app.terrainCamera : app.camera;
    if (ImGui::Button("Cadrer"))
        camera.frame(app.document.bounds());
    if (terrainEditor) {
        ImGui::SameLine();
        if (ImGui::Button("Elever"))
            app.tool = 3;
        ImGui::SameLine();
        if (ImGui::Button("Creuser"))
            app.tool = 4;
        ImGui::SameLine();
        if (ImGui::Button("Bloc"))
            app.tool = 5;
        ImGui::SameLine();
        if (ImGui::Button("Annuler") && app.document.undo())
            app.changed();
        if (app.tool == 5)
            ImGui::DragFloat3("Taille du bloc", &app.boxSize.x, .1F, .1F, 100);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("Droit : orbite | Milieu : deplacer | Molette : zoom | Clic : outil");
    const auto position = ImGui::GetCursorScreenPos();
    const auto size = ImGui::GetContentRegionAvail();
    if (size.x < 1 || size.y < 1) {
        ImGui::End();
        return;
    }
    ImGui::InvisibleButton(
        "##scene",
        size,
        static_cast<ImGuiButtonFlags>(static_cast<unsigned>(ImGuiButtonFlags_MouseButtonLeft)
                                      | static_cast<unsigned>(ImGuiButtonFlags_MouseButtonRight)
                                      | static_cast<unsigned>(ImGuiButtonFlags_MouseButtonMiddle)));
    app.viewportHovered = ImGui::IsItemHovered();
    const auto& io = ImGui::GetIO();
    auto eye = camera.eye();
    const auto forward = (camera.target - eye).normalized();
    const auto right = beyond_the_stars::cross(forward, Vec3{0, 0, 1}).normalized();
    const auto up = beyond_the_stars::cross(right, forward);
    if (app.viewportHovered) {
        camera.distance =
            std::clamp(camera.distance * std::exp(-io.MouseWheel * .12F), .001F, 1.e8F);
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Right)) {
            camera.yaw -= io.MouseDelta.x * .008F;
            camera.pitch = std::clamp(camera.pitch + io.MouseDelta.y * .008F, -1.55F, 1.55F);
        }
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
            camera.target =
                camera.target
                + (right * (-io.MouseDelta.x) + up * io.MouseDelta.y) * (camera.distance / size.y);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && app.tool != 0) {
            const float x = (io.MousePos.x - position.x) * 2 / size.x - 1;
            const float y = 1 - (io.MousePos.y - position.y) * 2 / size.y;
            const auto ray =
                (forward + (right * (x * size.x / size.y) + up * y) * std::tan(fieldOfView * .5F))
                    .normalized();
            const auto hit = app.document.pick(eye, ray);
            if (hit) {
                try {
                    if (app.tool == 5)
                        app.document.addBox(*hit + Vec3{0, 0, app.boxSize.z * .5F}, app.boxSize);
                    else if (app.tool >= 3)
                        app.document.sculpt(*hit,
                                            app.brushRadius,
                                            app.brushStrength * (app.tool == 3 ? 1.F : -1.F));
                    else if (!app.document.actors.empty()) {
                        auto& actor = app.document.actors.at(
                            static_cast<std::size_t>(app.document.view.selectedActor));
                        auto& point = app.tool == 1 ? actor.start : actor.goal;
                        point = *hit;
                        if (!app.document.groundMode)
                            point.z += actor.profile.radius + app.document.voxelSize;
                    }
                    app.changed();
                    app.error.clear();
                } catch (const std::exception& error) {
                    app.error = error.what();
                }
            }
        }
    }
    eye = camera.eye();
    sgl_set_context(contexts[terrainEditor ? 1U : 0U]);
    sgl_defaults();
    auto& target = targets[terrainEditor ? 1U : 0U];
    target.resize(static_cast<int>(size.x), static_cast<int>(size.y));
    sgl_viewportf(0, 0, size.x, size.y, true);
    sgl_scissor_rectf(0, 0, size.x, size.y, true);
    sgl_matrix_mode_projection();
    sgl_perspective(fieldOfView, size.x / size.y, camera.distance * .01F, camera.distance * 100);
    sgl_matrix_mode_modelview();
    sgl_lookat(eye.x, eye.y, eye.z, camera.target.x, camera.target.y, camera.target.z, 0, 0, 1);
    drawScene(app, terrainEditor);
    target.begin();
    sgl_draw();
    sg_end_pass();
    const bool flipped = sg_query_backend() == SG_BACKEND_GLCORE;
    ImGui::GetWindowDrawList()->AddImage(target.texture(),
                                         position,
                                         {position.x + size.x, position.y + size.y},
                                         flipped ? ImVec2{0, 1} : ImVec2{0, 0},
                                         flipped ? ImVec2{1, 0} : ImVec2{1, 1});
    const auto label = std::to_string(app.document.triangles.size()) + " triangles | "
                       + std::to_string(app.hiddenPrimitives) + " primitives hors budget";
    ImGui::GetWindowDrawList()->AddText(
        {position.x + 12, position.y + 12}, IM_COL32(190, 205, 220, 255), label.c_str());
    ImGui::End();
}
} // namespace bts_editor
