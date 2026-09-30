#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <cstdint>
#include <optional>

#include <bts_editor/actors/body.h>
#include <bts_editor/actors/behavior/behavior.h>
#include <bts_editor/flow_view.h>
#include <bts_editor/inspection_view.h>
#include <bts_editor/retained_routing.h>
#include <bts_editor/geometry/scene_object.h>
#include <bts_editor/scene/terrain/terrain_brush.h>
#include <bts_editor/view/layer_catalog.h>
#include <bts_editor/viewport_annotations.h>
// ImGuizmo requires the ImGui declarations first.
// clang-format off
#include <imgui.h>
#include <ImGuizmo.h>
// clang-format on
#include <beyond_the_stars/navigation/foundation/math_constants.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <sokol_gfx.h>
#include <string>
#include <vector>

#include <bts_editor/application.h>
#include <bts_editor/render_target.h>
#include <bts_editor/scene/editing/scene_edit.h>
#include <util/sokol_gl.h>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "bts_editor/scene/document.h"

namespace bts_editor {
namespace {
std::array<sgl_pipeline, 2> opaque{}, overlay{}, translucent{}, translucentOverlay{};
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
void triangleEdges(const Triangle& triangle, Vec3 offset) {
    line(triangle.a + offset, triangle.b + offset);
    line(triangle.b + offset, triangle.c + offset);
    line(triangle.c + offset, triangle.a + offset);
}
Vec3 placement(const Application& app, Vec3 point) {
    if (app.snapEnabled) {
        point.x = std::round(point.x / app.gridSize) * app.gridSize;
        point.y = std::round(point.y / app.gridSize) * app.gridSize;
    }
    return point;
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
void actorColor(std::size_t i, float brightness = 1) {
    const auto hue = std::fmod(static_cast<float>(i) * .618034F + .1F, 1.F);
    float r{}, g{}, b{};
    ImGui::ColorConvertHSVtoRGB(hue, .75F, brightness, r, g, b);
    sgl_c3f(r, g, b);
}
void regionColor(std::uint32_t region, const beyond_the_stars::Triangle& triangle) {
    const auto hue = std::fmod(static_cast<float>(region) * .618034F + .1F, 1.F);
    const float light =
        .55F + .3F * std::abs(beyond_the_stars::dot(triangle.normal(), Vec3{.3F, -.4F, .866F}));
    float r{}, g{}, b{};
    ImGui::ColorConvertHSVtoRGB(hue, .38F, light, r, g, b);
    sgl_c3f(r, g, b);
}
void drawScene(Application& app, bool terrainEditor) {
    const auto& d = app.document;
    const Vec3 lift{0, 0, std::max(.003F, d.ground.cellHeight * .12F)};
    auto view = d.view;
    if (terrainEditor) {
        view.visible.fill(false);
        view.visible[static_cast<std::size_t>(Layer::terrain)] = true;
        view.visible[static_cast<std::size_t>(Layer::actors)] = true;
        view.visible[static_cast<std::size_t>(Layer::program)] = true;
        view.visible[static_cast<std::size_t>(Layer::wireframe)] = app.terrainWireframe;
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
        for (std::size_t index = 0; index < d.triangles.size(); ++index) {
            const auto& t = d.triangles[index];
            if (budget(3)) {
                const float light =
                    .45F
                    + .55F * std::abs(beyond_the_stars::dot(t.normal(), Vec3{.3F, -.4F, .866F}));
                const bool selected = terrainEditor && app.selectedObject >= 0
                                      && d.triangleOwner(index) == app.selectedObject;
                const auto c =
                    selected ? std::array<float, 3>{.84F, .59F, .28F} : layerDefinitions[0].color;
                sgl_c3f(c[0] * light, c[1] * light, c[2] * light);
                vertex(t.a);
                vertex(t.b);
                vertex(t.c);
            }
        }
        sgl_end();
    }
    if (view.show(Layer::regions) && app.runner.current(d)) {
        if (view.xray)
            sgl_load_pipeline(overlay[terrainEditor ? 1U : 0U]);
        sgl_begin_triangles();
        const auto snapshots = visibleInspections(app.runner, view);
        for (const auto* snapshot : snapshots) {
            for (const auto& primitive : snapshot->primitives) {
                if (primitive.layer != beyond_the_stars::InspectionLayer::regions
                    || primitive.kind != beyond_the_stars::InspectionPrimitiveKind::triangle)
                    continue;
                if (view.regionFilter >= 0
                    && primitive.region != static_cast<std::uint32_t>(view.regionFilter))
                    continue;
                const beyond_the_stars::Triangle triangle{
                    primitive.points[0], primitive.points[1], primitive.points[2]};
                regionColor(primitive.region, triangle);
                if (budget(3)) {
                    vertex(triangle.a + lift * .5F);
                    vertex(triangle.b + lift * .5F);
                    vertex(triangle.c + lift * .5F);
                }
            }
        }
        sgl_end();
    }
    if (view.show(Layer::corridor) && app.runner.current(d)) {
        sgl_load_pipeline((view.xray ? translucentOverlay : translucent)[terrainEditor ? 1U : 0U]);
        const auto& c = layerDefinitions[static_cast<std::size_t>(Layer::corridor)].color;
        sgl_c4f(c[0], c[1], c[2], .5F);
        sgl_begin_triangles();
        for (std::size_t i = 0; i < app.runner.actors().size(); ++i) {
            if (!d.actors[i].enabled
                || (view.selectedActorOnly && static_cast<int>(i) != view.selectedActor))
                continue;
            for (const auto& span : app.actorRoute(i).path.topology) {
                if (!span.geometry.snapshot)
                    continue;
                const auto& vertices = span.geometry.snapshot->vertices;
                const bool volume = span.geometry.snapshot->geometry
                                    == beyond_the_stars::NavigationCorridorGeometry::volume;
                sgl_c4f(c[0], c[1], c[2], volume ? .09F : .5F);
                for (const auto& triangle : span.geometry.triangles())
                    if (budget(3))
                        for (const auto index : triangle)
                            vertex(vertices[index] + (volume ? Vec3{} : lift));
            }
        }
        sgl_end();
    }
    sgl_load_pipeline(opaque[terrainEditor ? 1U : 0U]);
    if (view.show(Layer::actors)) {
        sgl_load_pipeline(opaque[terrainEditor ? 1U : 0U]);
        sgl_begin_triangles();
        for (std::size_t i = 0; i < d.actors.size(); ++i) {
            const auto& actor = d.actors[i];
            if (!actor.enabled)
                continue;
            for (const auto& triangle : actorBodyGeometry(
                     actor.body, app.actorPosition(i), actor.profile.radius, actor.profile.height))
                if (budget(3)) {
                    actorColor(i,
                               .55F
                                   + .45F
                                         * std::abs(beyond_the_stars::dot(triangle.normal(),
                                                                          Vec3{.3F, -.4F, .866F})));
                    vertex(triangle.a);
                    vertex(triangle.b);
                    vertex(triangle.c);
                }
        }
        sgl_end();
    }
    if (view.xray)
        sgl_load_pipeline(overlay[terrainEditor ? 1U : 0U]);
    sgl_begin_lines();
    if (terrainEditor && app.grid) {
        sgl_c3f(.18F, .22F, .28F);
        const float step = app.gridSize;
        const float gridHeight = .025F * step;
        const auto center = app.terrainCamera.target;
        const float x = std::floor(center.x / step) * step, y = std::floor(center.y / step) * step;
        for (int i = -32; i <= 32; ++i) {
            const float offset = static_cast<float>(i) * step;
            line({x + offset, y - 32 * step, gridHeight}, {x + offset, y + 32 * step, gridHeight});
            line({x - 32 * step, y + offset, gridHeight}, {x + 32 * step, y + offset, gridHeight});
        }
    }
    if (terrainEditor && app.tool == EditTool::select && app.drag.target == EditTarget::none
        && app.selection == EditTarget::object && app.selectedObject >= 0
        && static_cast<std::size_t>(app.selectedObject) < d.objects().size()) {
        sgl_c3f(1, .75F, .25F);
        for (const auto& triangle :
             objectGeometry(d.objects()[static_cast<std::size_t>(app.selectedObject)]))
            if (budget(6)) {
                triangleEdges(triangle, lift);
            }
    }
    if (view.show(Layer::wireframe)) {
        color(Layer::wireframe);
        for (const auto& t : d.triangles)
            if (budget(6)) {
                triangleEdges(t, lift);
            }
    }
    if (view.show(Layer::bounds) && budget(24)) {
        color(Layer::bounds);
        box(d.bounds());
    }
    if (!terrainEditor && app.timelineIndex < 0 && app.runner.current(d)
        && view.show(Layer::traffic)) {
        color(Layer::traffic);
        for (const auto& observation : app.runner.trafficObservations())
            if (budget(24))
                box(observation.bounds);
    }
    if (terrainEditor && app.brushHit && budget(64)) {
        sgl_c3f(1.F, .85F, .3F);
        ring(*app.brushHit + lift, app.brushRadius);
    }
    if (!terrainEditor && app.runner.current(d) && view.show(Layer::reservations)) {
        color(Layer::reservations);
        const auto& actors = app.runner.actors();
        const auto* frame = app.timelineFrame();
        for (std::size_t index = 0; index < actors.size(); ++index) {
            if (view.selectedActorOnly && static_cast<int>(index) != view.selectedActor)
                continue;
            const auto& points = frame && index < frame->actors.size() && frame->actors[index].route
                                     ? frame->actors[index].route->reservations
                                     : actors[index].reservedPoints;
            const auto seconds = frame ? frame->seconds : app.runner.seconds;
            for (std::size_t point = 1; point < points.size(); ++point) {
                if (points[point].seconds < seconds || !budget(2))
                    continue;
                line(points[point - 1].position, points[point].position);
            }
        }
    }
    if (terrainEditor && app.preview) {
        sgl_c3f(.3F, 1, .65F);
        for (const auto& triangle : objectGeometry(*app.preview))
            if (budget(6)) {
                triangleEdges(triangle, lift);
            }
    }
    if (!terrainEditor && app.timelineIndex < 0 && app.runner.current(d)
        && view.show(Layer::flowField)) {
        color(Layer::flowField);
        const auto& actors = app.runner.actors();
        std::vector<const RetainedActorRouting*> drawn;
        for (std::size_t index = 0; index < actors.size(); ++index) {
            if (view.selectedActorOnly && static_cast<int>(index) != view.selectedActor)
                continue;
            const auto& entry = actors[index].retainedRouting;
            if (!entry || !entry->field || std::ranges::find(drawn, entry.get()) != drawn.end())
                continue;
            drawn.push_back(entry.get());
            const auto length =
                entry->provider->domain() == beyond_the_stars::navigation_domains::volume
                    ? d.voxelSize * .6F
                    : d.ground.cellSize * 2.F;
            const auto& cells = entry->field->entries;
            const auto count =
                static_cast<std::size_t>(std::clamp(view.maximumFlowArrows, 16, 4096));
            const auto stride = cells.empty() ? 1 : 1 + (cells.size() - 1) / count;
            for (std::size_t cell = 0; cell < cells.size(); cell += stride)
                if (const auto arrow = flowArrow(cells[cell], length)) {
                    if (!budget(6))
                        break;
                    for (const auto point : *arrow)
                        vertex(point + lift);
                }
        }
    }
    for (std::size_t i = 0; i < d.actors.size(); ++i) {
        const auto& actor = d.actors[i];
        if (!actor.enabled || (view.selectedActorOnly && static_cast<int>(i) != view.selectedActor))
            continue;
        actorColor(i);
        if (view.show(Layer::actors) && app.selection == EditTarget::agent
            && static_cast<int>(i) == view.selectedActor && budget(64))
            ring(app.actorPosition(i) + lift, actor.profile.radius * 1.3F);
        if (view.show(Layer::dynamics) && budget(4)) {
            if (const auto* frame = app.actorDynamics(i)) {
                const auto& pose = frame->motion.state.transform;
                const auto origin = pose.translation + Vec3{0, 0, actor.profile.height * .5F};
                const auto length = std::max(actor.profile.height, actor.profile.radius * 2);
                sgl_c3f(.2F, .8F, 1.F);
                line(origin, origin + pose.forward * length);
                sgl_c3f(1.F, .65F, .2F);
                line(origin, origin + pose.up * length);
            }
        }
        if (view.show(Layer::program)) {
            sgl_end();
            sgl_load_pipeline(overlay[terrainEditor ? 1U : 0U]);
            sgl_begin_lines();
            color(Layer::program);
            auto previous = actor.start;
            auto goals = behaviorTargets(actor.behavior, actor.start, actor.goal);
            if (app.document.formation.enabled) {
                goals.clear();
                if (app.runner.current(app.document) && i < app.runner.actors().size()) {
                    const auto& route = app.actorRoute(i).path;
                    if (!route.points.empty()) {
                        previous = route.points.front().position;
                        goals.push_back(route.points.back().position);
                    }
                }
            }
            for (const auto target : goals) {
                if (budget(76)) {
                    for (int segment = 0; segment < 12; segment += 2) {
                        line(previous + (target - previous) * (static_cast<float>(segment) / 12)
                                 + lift,
                             previous + (target - previous) * (static_cast<float>(segment + 1) / 12)
                                 + lift);
                    }
                    ring(target + lift, .15F);
                }
                previous = target;
            }
            sgl_end();
            sgl_load_pipeline(view.xray ? overlay[terrainEditor ? 1U : 0U]
                                        : opaque[terrainEditor ? 1U : 0U]);
            sgl_begin_lines();
        }
    }
    if (app.runner.current(d)) {
        const auto snapshots = visibleInspections(app.runner, view);
        for (const auto* snapshot : snapshots) {
            for (const auto& primitive : snapshot->primitives) {
                std::optional<Layer> layer;
                using beyond_the_stars::InspectionLayer;
                using beyond_the_stars::InspectionPrimitiveKind;
                switch (primitive.layer) {
                    case InspectionLayer::occupiedCells:
                        layer = Layer::voxels;
                        break;
                    case InspectionLayer::surface:
                        layer = Layer::navmesh;
                        break;
                    case InspectionLayer::partitions:
                        layer = Layer::tiles;
                        break;
                    case InspectionLayer::links:
                        layer = Layer::links;
                        break;
                    case InspectionLayer::regions:
                        if (primitive.kind == InspectionPrimitiveKind::box
                            && (view.regionFilter < 0
                                || primitive.region
                                       == static_cast<std::uint32_t>(view.regionFilter)))
                            layer = Layer::regions;
                        break;
                }
                if (!layer || !view.show(*layer))
                    continue;
                color(*layer);
                if (*layer == Layer::regions)
                    regionColor(primitive.region,
                                {primitive.points[0], primitive.points[1], primitive.points[3]});
                switch (primitive.kind) {
                    case InspectionPrimitiveKind::point:
                        if (budget(6)) {
                            const float radius = std::max(.01F, d.ground.cellSize * .05F);
                            const auto p = primitive.points[0];
                            line(p - Vec3{radius, 0, 0}, p + Vec3{radius, 0, 0});
                            line(p - Vec3{0, radius, 0}, p + Vec3{0, radius, 0});
                            line(p - Vec3{0, 0, radius}, p + Vec3{0, 0, radius});
                        }
                        break;
                    case InspectionPrimitiveKind::line:
                        if (budget(2))
                            line(primitive.points[0] + lift, primitive.points[1] + lift);
                        break;
                    case InspectionPrimitiveKind::triangle:
                        if ((view.regionFilter < 0
                             || primitive.region == static_cast<std::uint32_t>(view.regionFilter))
                            && budget(6))
                            triangleEdges(
                                {primitive.points[0], primitive.points[1], primitive.points[2]},
                                lift);
                        break;
                    case InspectionPrimitiveKind::box:
                        if (budget(24)) {
                            for (std::size_t corner = 0; corner < 8; ++corner)
                                for (std::size_t axis = 1; axis <= 4; axis <<= 1U)
                                    if ((corner & axis) == 0)
                                        line(primitive.points[corner],
                                             primitive.points[corner | axis]);
                        }
                        break;
                }
            }
        }
        for (std::size_t i = 0; i < app.runner.actors().size(); ++i) {
            if (view.selectedActorOnly && static_cast<int>(i) != view.selectedActor)
                continue;
            const auto& a = app.runner.actors()[i];
            const auto& route = app.actorRoute(i);
            if (!d.actors[i].enabled)
                continue;
            const std::vector<std::vector<Vec3>> emptyGuides;
            const auto& guides = app.timelineFrame() ? app.timelineFrame()->actors[i].route->guides
                                 : a.actions         ? a.actions->guides()
                                                     : emptyGuides;
            actorColor(i);
            const auto& preview =
                app.timelineFrame() ? app.timelineFrame()->actors[i].route->preview : a.preview;
            const bool discretePreview =
                view.show(Layer::curve) && preview && preview->spans.empty();
            if (view.show(Layer::path) || discretePreview) {
                color(Layer::path);
                for (std::size_t j = 1; j < route.path.points.size(); ++j)
                    if (!std::any_of(
                            guides.begin(),
                            guides.end(),
                            [&](const auto& guide) {
                                return !guide.empty()
                                       && (guide.front() - route.path.points[j - 1].position)
                                                  .length()
                                              < 1.e-5F
                                       && (guide.back() - route.path.points[j].position).length()
                                              < 1.e-5F;
                            })
                        && budget(2))
                        line(route.path.points[j - 1].position + lift * 2,
                             route.path.points[j].position + lift * 2);
            }
            if (view.show(Layer::links) || view.show(Layer::path) || view.show(Layer::curve)) {
                color(Layer::links);
                for (const auto& guide : guides)
                    for (std::size_t j = 1; j < guide.size(); ++j)
                        if (budget(2))
                            line(guide[j - 1] + lift * 2, guide[j] + lift * 2);
            }
            if (view.show(Layer::curve)) {
                actorColor(i);
                if (preview)
                    for (const auto& span : preview->spans)
                        for (std::size_t j = 1; j < span.size(); ++j)
                            if (budget(2))
                                line(span[j - 1], span[j]);
            }
            if (view.show(Layer::trails)) {
                color(Layer::trails);
                for (std::size_t j = 1;
                     j < (app.timelineFrame() ? app.timelineFrame()->actors[i].trailSize
                                              : a.trail.size());
                     ++j)
                    if (budget(2))
                        line(a.trail[j - 1] + lift * 3, a.trail[j] + lift * 3);
            }
            if (view.show(Layer::velocity) && budget(2)) {
                color(Layer::velocity);
                line(app.actorPosition(i) + lift,
                     app.actorPosition(i) + lift + app.actorVelocity(i));
            }
            if (view.show(Layer::avoidance) && budget(64)) {
                color(Layer::avoidance);
                ring(app.actorPosition(i) + lift,
                     beyond_the_stars::AvoidanceAgentSettings{}.neighbourDistance);
            }
            if (view.show(Layer::corridorDetails)) {
                color(Layer::corridor);
                for (const auto& span : route.path.topology) {
                    if (!span.geometry.snapshot)
                        continue;
                    const auto& vertices = span.geometry.snapshot->vertices;
                    const auto offset =
                        span.geometry.snapshot->geometry
                                == beyond_the_stars::NavigationCorridorGeometry::volume
                            ? Vec3{}
                            : lift;
                    for (const auto& triangle : span.geometry.triangles())
                        if (budget(6))
                            for (std::size_t j = 0; j < 3; ++j)
                                line(vertices[triangle[j]] + offset,
                                     vertices[triangle[(j + 1) % 3]] + offset);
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
Vec3 Camera::eye() const {
    return target
           + Vec3{std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch), std::sin(pitch)}
                 * distance;
}
void Camera::matrices(float aspect, Matrix& view, Matrix& projection) const {
    const auto origin = eye(), f = (target - origin).normalized(),
               r = beyond_the_stars::cross(f, Vec3{0, 0, 1}).normalized(),
               u = beyond_the_stars::cross(r, f);
    view = {r.x,
            u.x,
            -f.x,
            0,
            r.y,
            u.y,
            -f.y,
            0,
            r.z,
            u.z,
            -f.z,
            0,
            -beyond_the_stars::dot(r, origin),
            -beyond_the_stars::dot(u, origin),
            beyond_the_stars::dot(f, origin),
            1};
    const float nearPlane = distance * .01F, farPlane = distance * 100,
                t = 1 / std::tan(fieldOfView * .5F);
    projection = {t / aspect,
                  0,
                  0,
                  0,
                  0,
                  t,
                  0,
                  0,
                  0,
                  0,
                  -(farPlane + nearPlane) / (farPlane - nearPlane),
                  -1,
                  0,
                  0,
                  -2 * farPlane * nearPlane / (farPlane - nearPlane),
                  0};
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
        pipeline.colors[0].blend.enabled = true;
        pipeline.colors[0].blend.src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA;
        pipeline.colors[0].blend.dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        pipeline.colors[0].blend.src_factor_alpha = SG_BLENDFACTOR_ONE;
        pipeline.colors[0].blend.dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        translucentOverlay[i] = sgl_make_pipeline(pipeline);
        pipeline.depth.compare = SG_COMPAREFUNC_LESS_EQUAL;
        translucent[i] = sgl_make_pipeline(pipeline);
    }
}
void shutdownRenderer() {
    for (auto& target : targets)
        target.release();
    for (std::size_t i = 0; i < contexts.size(); ++i) {
        sgl_set_context(contexts[i]);
        sgl_destroy_pipeline(opaque[i]);
        sgl_destroy_pipeline(overlay[i]);
        sgl_destroy_pipeline(translucent[i]);
        sgl_destroy_pipeline(translucentOverlay[i]);
        sgl_destroy_context(contexts[i]);
    }
    sgl_shutdown();
}
namespace {
void drawViewportContent(Application& app, bool terrainEditor) {
    auto& camera = terrainEditor ? app.terrainCamera : app.camera;
    if (ImGui::Button("Cadrer"))
        camera.frame(app.document.geometryBounds());
    if (terrainEditor) {
        ImGui::SameLine();
        ImGui::TextUnformatted("W / E / R : transformer | F : selection");
    }
    ImGui::SameLine();
    ImGui::TextDisabled("[Navigation souris]");
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Droit : orbite | Milieu : deplacer | Molette : zoom | Clic : outil");
    if (app.tool != EditTool::select) {
        ImGui::SameLine();
        if (ImGui::Button("Terminer [Echap]") || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            if (app.tool == EditTool::waypoint || app.tool == EditTool::start
                || app.tool == EditTool::goal || app.tool == EditTool::center)
                app.popup = EditTarget::agent;
            app.tool = EditTool::select;
            app.pointToPlace = -1;
        }
    }
    const auto position = ImGui::GetCursorScreenPos();
    const auto size = ImGui::GetContentRegionAvail();
    if (size.x < 1 || size.y < 1) {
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
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            app.rightOrbit = false;
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Right)) {
            app.rightOrbit = true;
            camera.yaw -= io.MouseDelta.x * .008F;
            camera.pitch = std::clamp(camera.pitch + io.MouseDelta.y * .008F, -1.55F, 1.55F);
        }
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
            camera.target =
                camera.target
                + (right * (-io.MouseDelta.x) + up * io.MouseDelta.y) * (camera.distance / size.y);
    }
    Matrix view{}, projection{};
    camera.matrices(size.x / size.y, view, projection);
    auto* drawList = ImGui::GetWindowDrawList();
    // Draw the render target before the overlay gizmo in the same ImGui command list.
    auto& target = targets[terrainEditor ? 1U : 0U];
    target.resize(static_cast<int>(size.x), static_cast<int>(size.y));
    const bool flipped = sg_query_backend() == SG_BACKEND_GLCORE;
    drawList->AddImage(target.texture(),
                       position,
                       {position.x + size.x, position.y + size.y},
                       flipped ? ImVec2{0, 1} : ImVec2{0, 0},
                       flipped ? ImVec2{1, 0} : ImVec2{1, 1});
    bool overGizmo = false;
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        app.brushEditing = false;
    app.brushHit.reset();
    ImGuizmo::SetDrawlist(drawList);
    ImGuizmo::SetRect(position.x, position.y, size.x, size.y);
    if (terrainEditor && app.drag.target == EditTarget::none && app.selection == EditTarget::object
        && app.selectedObject >= 0
        && static_cast<std::size_t>(app.selectedObject) < app.document.objects().size()) {
        if (!io.WantTextInput) {
            if (ImGui::IsKeyPressed(ImGuiKey_W))
                app.gizmoOperation = 0;
            if (ImGui::IsKeyPressed(ImGuiKey_E))
                app.gizmoOperation = 1;
            if (ImGui::IsKeyPressed(ImGuiKey_R))
                app.gizmoOperation = 2;
        }
        auto object = app.document.objects()[static_cast<std::size_t>(app.selectedObject)];
        ImGuizmo::SetDrawlist(drawList);
        ImGuizmo::SetRect(position.x, position.y, size.x, size.y);
        ImGuizmo::SetOrthographic(false);
        const std::array<ImGuizmo::OPERATION, 3> operations{
            ImGuizmo::TRANSLATE, ImGuizmo::ROTATE, ImGuizmo::SCALE};
        const float snapValue = app.gizmoOperation == 0   ? app.gridSize
                                : app.gizmoOperation == 1 ? app.rotationSnap
                                                          : .1F;
        const std::array<float, 3> snap{snapValue, snapValue, snapValue};
        if (ImGuizmo::Manipulate(view.data(),
                                 projection.data(),
                                 operations.at(static_cast<std::size_t>(app.gizmoOperation)),
                                 app.localAxes ? ImGuizmo::LOCAL : ImGuizmo::WORLD,
                                 object.transform.data(),
                                 nullptr,
                                 app.snapEnabled ? snap.data() : nullptr)) {
            try {
                app.document.updateObject(
                    static_cast<std::size_t>(app.selectedObject), object, !app.gizmoEditing);
                app.gizmoEditing = true;
                app.changed();
            } catch (const std::exception& error) {
                app.error = error.what();
            }
        }
        if (!ImGuizmo::IsUsing())
            app.gizmoEditing = false;
        overGizmo = ImGuizmo::IsOver() || ImGuizmo::IsUsing();
    }
    bool placeDropped = false;
    app.preview.reset();
    if (terrainEditor && ImGui::BeginDragDropTarget()) {
        if (const auto* payload = ImGui::AcceptDragDropPayload("SCENE_OBJECT")) {
            app.objectKind = *static_cast<const int*>(payload->Data);
            app.tool = EditTool::object;
            placeDropped = true;
        }
        ImGui::EndDragDropTarget();
    }
    if ((app.viewportHovered || placeDropped || app.drag.target != EditTarget::none)
        && !overGizmo) {
        Vec3 rayOrigin{}, rayDirection{};
        ImGuizmo::ComputeMouseRay(view.data(),
                                  projection.data(),
                                  io.MousePos,
                                  position,
                                  size,
                                  &rayOrigin.x,
                                  &rayDirection.x);
        auto hit = app.document.pick(rayOrigin, rayDirection);
        if (!hit && terrainEditor)
            hit = planeHit(rayOrigin, rayDirection, 0);
        if (terrainEditor && app.tool == EditTool::object && hit) {
            app.preview = makeObject(static_cast<ObjectKind>(app.objectKind), placement(app, *hit));
        }
        try {
            sceneViewportInput(app, rayOrigin, rayDirection, hit);
            if (terrainEditor && hit
                && (app.tool == EditTool::raise || app.tool == EditTool::lower
                    || app.tool == EditTool::flatten || app.tool == EditTool::smooth)) {
                app.brushHit = hit;
                if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                    TerrainBrush brush;
                    brush.radius = app.brushRadius;
                    brush.amount = app.brushStrength * std::min(io.DeltaTime, .1F)
                                   * (app.tool == EditTool::lower ? -1.F : 1.F);
                    brush.targetHeight = app.brushHeight;
                    brush.operation = app.tool == EditTool::flatten  ? BrushOperation::flatten
                                      : app.tool == EditTool::smooth ? BrushOperation::smooth
                                                                     : BrushOperation::elevate;
                    app.document.paint(*hit, brush, !app.brushEditing);
                    app.brushEditing = true;
                    app.changed();
                }
            }
        } catch (const std::exception& error) {
            app.error = error.what();
        }
        if (terrainEditor && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || placeDropped)) {
            try {
                if (hit && app.tool != EditTool::select) {
                    if (app.tool == EditTool::object) {
                        app.document.addObject(makeObject(static_cast<ObjectKind>(app.objectKind),
                                                          placement(app, *hit)));
                        app.selectedObject = static_cast<int>(app.document.objects().size() - 1);
                        app.selection = EditTarget::object;
                        app.changed();
                        app.tool = EditTool::select;
                    }
                    app.error.clear();
                }
            } catch (const std::exception& error) {
                app.error = error.what();
            }
        }
    }
    drawScenePopups(app);
    sgl_set_context(contexts[terrainEditor ? 1U : 0U]);
    sgl_defaults();
    sgl_viewportf(0, 0, size.x, size.y, true);
    sgl_matrix_mode_projection();
    sgl_load_matrix(projection.data());
    sgl_matrix_mode_modelview();
    sgl_load_matrix(view.data());
    drawScene(app, terrainEditor);
    target.begin();
    sgl_draw();
    sg_end_pass();
    drawViewportAnnotations(app, view, projection, position, size);
}
} // namespace
void drawViewport(Application& app) {
    ImGui::Begin("Espace 3D", nullptr, ImGuiWindowFlags_NoScrollbar);
    ImGuizmo::BeginFrame();
    if (ImGui::BeginTabBar("##workspaces")) {
        for (int i = 0; i < 2; ++i) {
            const auto flags =
                app.requestedTab == i ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
            if (ImGui::BeginTabItem(
                    i == 0 ? "Navigation & regions" : "Editeur de terrain", nullptr, flags)) {
                if (app.terrainWorkspace != (i == 1)) {
                    app.tool = EditTool::select;
                    app.gizmoEditing = false;
                    app.inspectorEditing = false;
                    app.drag = {};
                }
                app.terrainWorkspace = i == 1;
                drawViewportContent(app, i == 1);
                ImGui::EndTabItem();
            }
        }
        app.requestedTab = -1;
        ImGui::EndTabBar();
    }
    ImGui::End();
}
} // namespace bts_editor
