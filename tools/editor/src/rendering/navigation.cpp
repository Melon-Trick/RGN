#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "beyond_the_stars/navigation/foundation/navigation_inspection.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "bts_editor/rendering/scene_renderer.h"
#include "bts_editor/view/layer_catalog.h"
#include "bts_editor/view/view_options.h"
#include "draw_context.h"
namespace bts_editor::rendering {
void DrawContext::regions() {
    if (view.show(Layer::regions) && scene.current()) {
        if (view.xray)
            sink.pipeline(Pipeline::overlay);
        sink.begin(Primitive::triangles);
        const auto snapshots = scene.inspections(view);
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
        sink.end();
    }
}
void DrawContext::corridors() {
    if (view.show(Layer::corridor) && scene.current()) {
        sink.pipeline(view.xray ? Pipeline::translucentOverlay : Pipeline::translucent);
        const auto& c = layerDefinitions[static_cast<std::size_t>(Layer::corridor)].color;
        sink.color(c[0], c[1], c[2], .5F);
        sink.begin(Primitive::triangles);
        for (std::size_t i = 0; i < scene.simulatedActors(); ++i) {
            if (!d.actors[i].enabled
                || (view.selectedActorOnly && static_cast<int>(i) != view.selectedActor))
                continue;
            corridorSurface(*scene.actor(i).route);
        }
        sink.end();
    }
}
void DrawContext::inspection() {
    if (!scene.current())
        return;
    for (const auto* snapshot : scene.inspections(view))
        for (const auto& primitive : snapshot->primitives) {
            const auto layer = inspectionLayer(primitive);
            if (!layer || !view.show(*layer))
                continue;
            color(*layer);
            if (*layer == Layer::regions)
                regionColor(primitive.region,
                            {primitive.points[0], primitive.points[1], primitive.points[3]});
            inspectionPrimitive(primitive);
        }
}

void DrawContext::corridorSurface(const beyond_the_stars::PathResult& route) {
    const auto& c = layerDefinitions[static_cast<std::size_t>(Layer::corridor)].color;
    for (const auto& span : route.path.topology) {
        if (!span.geometry.snapshot)
            continue;
        const auto& vertices = span.geometry.snapshot->vertices;
        const bool volume = span.geometry.snapshot->geometry
                            == beyond_the_stars::NavigationCorridorGeometry::volume;
        sink.color(c[0], c[1], c[2], volume ? .09F : .5F);
        for (const auto& triangle : span.geometry.triangles())
            if (budget(3))
                for (const auto index : triangle)
                    vertex(vertices[index] + (volume ? Vec3{} : lift));
    }
}

void DrawContext::inspectionPrimitive(const beyond_the_stars::InspectionPrimitive& primitive) {
    using beyond_the_stars::InspectionPrimitiveKind;
    switch (primitive.kind) {
        case InspectionPrimitiveKind::point:
            if (budget(6)) {
                const float radius = std::max(.01F, d.cellSize * .05F);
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
                triangleEdges({primitive.points[0], primitive.points[1], primitive.points[2]},
                              lift);
            break;
        case InspectionPrimitiveKind::box:
            if (budget(24)) {
                for (std::size_t corner = 0; corner < 8; ++corner)
                    for (std::size_t axis = 1; axis <= 4; axis <<= 1U)
                        if ((corner & axis) == 0)
                            line(primitive.points[corner], primitive.points[corner | axis]);
            }
            break;
    }
}

std::optional<Layer>
DrawContext::inspectionLayer(const beyond_the_stars::InspectionPrimitive& primitive) const {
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
                    || primitive.region == static_cast<std::uint32_t>(view.regionFilter)))
                layer = Layer::regions;
            break;
    }

    return layer;
}
} // namespace bts_editor::rendering
