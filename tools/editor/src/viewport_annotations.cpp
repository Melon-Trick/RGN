#include <algorithm>
#include <cstddef>
#include <imgui.h>
#include <optional>
#include <string>

#include <rgn_editor/application.h>
#include <rgn_editor/geometry/scene_object.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/viewport_annotations.h>

namespace rgn_editor {
void drawViewportAnnotations(const Application& app,
                             const Matrix& view,
                             const Matrix& projection,
                             ImVec2 origin,
                             ImVec2 size) {
    auto* draw = ImGui::GetWindowDrawList();
    draw->PushClipRect(origin, {origin.x + size.x, origin.y + size.y}, true);
    auto label = std::to_string(app.document.triangles.size()) + " triangles terrain";
    if (!app.terrainWorkspace && app.runner.current(app.document))
        label += " | "
                 + std::to_string(
                     app.runner.inspection(app.document.view.selectedActor).primitives.size())
                 + " primitives nav";
    if (app.hiddenPrimitives > 0)
        label += " | " + std::to_string(app.hiddenPrimitives) + " hors budget";
    draw->AddText({origin.x + 12, origin.y + 12}, IM_COL32(190, 205, 220, 255), label.c_str());
    const auto& options = app.document.view;
    if (!app.terrainWorkspace && options.show(Layer::path) && app.runner.current(app.document)
        && options.selectedActor >= 0
        && static_cast<std::size_t>(options.selectedActor) < app.runner.actors().size()) {
        const auto& route = app.actorRoute(static_cast<std::size_t>(options.selectedActor));
        if (route && !route.path.points.empty()) {
            std::optional<ImVec4> previousLabel;
            const auto annotate = [&](Vec3 point, const char* text, bool failed = false) {
                const auto camera = transformPoint(view, point);
                const float w = projection[3] * camera.x + projection[7] * camera.y
                                + projection[11] * camera.z + projection[15];
                if (w <= 0)
                    return;
                const auto projected = transformPoint(projection, camera) / w;
                if (projected.x < -1 || projected.x > 1 || projected.y < -1 || projected.y > 1)
                    return;
                const ImVec2 at{origin.x + (projected.x + 1) * .5F * size.x,
                                origin.y + (1 - projected.y) * .5F * size.y};
                const auto extent = ImGui::CalcTextSize(text);
                const float width = extent.x + 10, height = extent.y + 10;
                const float x =
                    std::clamp(at.x + 7, origin.x, origin.x + std::max(0.F, size.x - width));
                float y = std::clamp(at.y - 5, origin.y, origin.y + std::max(0.F, size.y - height));
                if (previousLabel && x < previousLabel->z && x + width > previousLabel->x
                    && y < previousLabel->w && y + height > previousLabel->y) {
                    y = previousLabel->w + 6;
                    if (y + height > origin.y + size.y)
                        y = previousLabel->y - height - 6;
                }
                const auto color =
                    failed ? IM_COL32(255, 95, 75, 255) : IM_COL32(80, 210, 255, 255);
                draw->AddCircleFilled(at, failed ? 7 : 4, color);
                draw->AddLine(at, {x, y + height * .5F}, color);
                draw->AddRectFilled({x, y}, {x + width, y + height}, IM_COL32(12, 18, 26, 230), 3);
                draw->AddText({x + 5, y + 5}, color, text);
                previousLabel = {x, y, x + width, y + height};
            };
            annotate(route.path.points.front().position, "Depart trajet");
            const auto& state = app.runner.actors()[static_cast<std::size_t>(options.selectedActor)];
            annotate(route.path.points.back().position, state.arrivalSubset ? "Place d'arrivee" : "Cible");
            if (state.arrivalSubset && !state.targets.empty())
                annotate(state.targets.at(state.targetIndex), "But demande");
            const auto& reports = app.runner.report().agents;
            const auto index = static_cast<std::size_t>(options.selectedActor);
            if (index < reports.size() && reports[index].failure
                && (!app.timelineFrame()
                    || reports[index].failure->seconds <= app.timelineFrame()->seconds))
                annotate(reports[index].failure->position, "Premier echec", true);
        }
    }
    draw->PopClipRect();
}
} // namespace rgn_editor
