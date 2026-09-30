
#include <algorithm>
#include <cstddef>
#include <vector>

#include <bts_editor/flow_view.h>

#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "bts_editor/view/view_options.h"
#include "draw_context.h"
namespace bts_editor::rendering {
void DrawContext::traffic() {
    if (!terrainEditor && scene.live() && scene.current() && view.show(Layer::traffic)) {
        color(Layer::traffic);
        for (const auto& observation : scene.traffic())
            if (budget(24))
                box(observation.bounds);
    }
}
void DrawContext::reservations() {
    if (!terrainEditor && scene.current() && view.show(Layer::reservations)) {
        color(Layer::reservations);
        const auto actorCount = scene.simulatedActors();
        for (std::size_t index = 0; index < actorCount; ++index) {
            if (view.selectedActorOnly && static_cast<int>(index) != view.selectedActor)
                continue;
            const auto points = scene.actor(index).reservedPoints;
            const auto seconds = scene.seconds();
            for (std::size_t point = 1; point < points.size(); ++point) {
                if (points[point].seconds < seconds || !budget(2))
                    continue;
                line(points[point - 1].position, points[point].position);
            }
        }
    }
}
void DrawContext::flow() {
    if (!terrainEditor && scene.live() && scene.current() && view.show(Layer::flowField)) {
        color(Layer::flowField);
        const auto actorCount = scene.simulatedActors();
        std::vector<const void*> drawn;
        for (std::size_t index = 0; index < actorCount; ++index) {
            if (view.selectedActorOnly && static_cast<int>(index) != view.selectedActor)
                continue;
            const auto entry = scene.actor(index).flow;
            if (!entry.identity || !entry.field
                || std::ranges::find(drawn, entry.identity) != drawn.end())
                continue;
            drawn.push_back(entry.identity);
            flowEntries(entry);
        }
    }
}
void DrawContext::flowEntries(const FlowView& entry) {
    const auto length = entry.domain == beyond_the_stars::navigation_domains::volume
                            ? d.voxelSize * .6F
                            : d.cellSize * 2.F;
    const auto& cells = entry.field->entries;
    const auto count = static_cast<std::size_t>(std::clamp(view.maximumFlowArrows, 16, 4096));
    const auto stride = cells.empty() ? 1 : 1 + (cells.size() - 1) / count;
    for (std::size_t cell = 0; cell < cells.size(); cell += stride)
        if (const auto arrow = flowArrow(cells[cell], length)) {
            if (!budget(6))
                break;
            for (const auto point : *arrow)
                vertex(point + lift);
        }
}
} // namespace bts_editor::rendering
