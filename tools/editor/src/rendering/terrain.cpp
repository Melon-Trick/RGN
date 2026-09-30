
#include <array>
#include <cmath>
#include <cstddef>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "bts_editor/geometry/scene_object.h"
#include "bts_editor/rendering/scene_renderer.h"
#include "bts_editor/view/layer_catalog.h"
#include "bts_editor/view/view_options.h"
#include "draw_context.h"
namespace bts_editor::rendering {
void DrawContext::terrain() {
    if (view.show(Layer::terrain)) {
        sink.begin(Primitive::triangles);
        for (std::size_t index = 0; index < d.triangles.size(); ++index) {
            const auto& t = d.triangles[index];
            if (budget(3)) {
                const float light =
                    .45F
                    + .55F * std::abs(beyond_the_stars::dot(t.normal(), Vec3{.3F, -.4F, .866F}));
                const bool selected = terrainEditor && editor.selectedObject >= 0
                                      && scene.triangleOwner(index) == editor.selectedObject;
                const auto c =
                    selected ? std::array<float, 3>{.84F, .59F, .28F} : layerDefinitions[0].color;
                sink.color(c[0] * light, c[1] * light, c[2] * light);
                vertex(t.a);
                vertex(t.b);
                vertex(t.c);
            }
        }
        sink.end();
    }
}
void DrawContext::editorLines() {
    if (terrainEditor && editor.grid) {
        sink.color(.18F, .22F, .28F);
        const float step = editor.gridSize;
        const float gridHeight = .025F * step;
        const auto center = editor.gridCenter;
        const float x = std::floor(center.x / step) * step, y = std::floor(center.y / step) * step;
        for (int i = -32; i <= 32; ++i) {
            const float offset = static_cast<float>(i) * step;
            line({x + offset, y - 32 * step, gridHeight}, {x + offset, y + 32 * step, gridHeight});
            line({x - 32 * step, y + offset, gridHeight}, {x + 32 * step, y + offset, gridHeight});
        }
    }
    if (terrainEditor && editor.selectedObjectEdges && editor.selectedObject >= 0
        && static_cast<std::size_t>(editor.selectedObject) < d.objects.size()) {
        sink.color(1, .75F, .25F);
        for (const auto& triangle :
             objectGeometry(d.objects[static_cast<std::size_t>(editor.selectedObject)]))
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
        box(scene.bounds());
    }
}
void DrawContext::brush() {
    if (terrainEditor && editor.brushHit && budget(64)) {
        sink.color(1.F, .85F, .3F);
        ring(*editor.brushHit + lift, editor.brushRadius);
    }
}
void DrawContext::preview() {
    if (terrainEditor && editor.preview) {
        sink.color(.3F, 1, .65F);
        for (const auto& triangle : objectGeometry(*editor.preview))
            if (budget(6)) {
                triangleEdges(triangle, lift);
            }
    }
}
void DrawContext::vertices() {
    if (view.show(Layer::vertices)) {
        color(Layer::vertices);
        sink.pointSize(3);
        sink.begin(Primitive::points);
        for (const auto& t : d.triangles)
            if (budget(3)) {
                vertex(t.a + lift);
                vertex(t.b + lift);
                vertex(t.c + lift);
            }
        sink.end();
    }
}
} // namespace bts_editor::rendering
