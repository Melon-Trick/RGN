#include <cstddef>

#include <rgn_editor/geometry/scene_object.h>
// ImGuizmo requires the ImGui declarations first.
// clang-format off
#include <imgui.h>
#include <ImGuizmo.h>
// clang-format on
#include <algorithm>
#include <array>
#include <exception>

#include <rgn_editor/application.h>
#include <rgn_editor/scene/editing/scene_edit.h>

namespace rgn_editor {
void drawObjectPalette(Application& app) {
    ImGui::SeparatorText("Bibliotheque 3D");
    for (std::size_t i = 0; i < objectPresets.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::Button(objectPresets[i].name, {145, 27})) {
            app.objectKind = static_cast<int>(i);
            app.tool = EditTool::object;
        }
        if (ImGui::BeginDragDropSource()) {
            const int kind = static_cast<int>(i);
            ImGui::SetDragDropPayload("SCENE_OBJECT", &kind, sizeof(kind));
            ImGui::TextUnformatted(objectPresets[i].name);
            ImGui::EndDragDropSource();
        }
        ImGui::PopID();
        if (i % 2 == 0)
            ImGui::SameLine();
    }
    ImGui::TextWrapped("Choisir puis cliquer, ou glisser dans la vue.");
    ImGui::SeparatorText("Objets de la scene");
    ImGui::BeginChild("##objects", {0, 150}, ImGuiChildFlags_Borders);
    for (std::size_t i = 0; i < app.document.objects().size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::Selectable(app.document.objects()[i].name.c_str(),
                              app.selectedObject == static_cast<int>(i))) {
            app.selectedObject = static_cast<int>(i);
            app.selection = EditTarget::object;
            app.tool = EditTool::select;
        }
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
            app.selectedObject = static_cast<int>(i);
            app.selection = EditTarget::object;
            app.popup = EditTarget::object;
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
}
namespace {
void objectActions(Application& app, bool buttons) {
    if (app.selectedObject < 0
        || static_cast<std::size_t>(app.selectedObject) >= app.document.objects().size())
        return;
    const auto index = static_cast<std::size_t>(app.selectedObject);
    auto object = app.document.objects()[index];
    const bool shortcuts = !ImGui::GetIO().WantTextInput && !ImGui::IsAnyItemActive();
    const bool control = ImGui::GetIO().KeyCtrl;
    if ((buttons && ImGui::Button("Dupliquer Ctrl+D"))
        || (shortcuts && control && ImGui::IsKeyPressed(ImGuiKey_D))) {
        object.transform[12] += app.gridSize;
        object.name += " copie";
        app.document.addObject(object);
        app.selectedObject = static_cast<int>(app.document.objects().size() - 1);
        app.changed();
    }
    if ((buttons && ImGui::Button("Supprimer [Suppr]"))
        || (shortcuts && ImGui::IsKeyPressed(ImGuiKey_Delete))) {
        app.document.removeObject(index);
        app.selectedObject = -1;
        app.changed();
    }
    if ((buttons && ImGui::Button("Cadrer la selection [F]"))
        || (shortcuts && ImGui::IsKeyPressed(ImGuiKey_F))) {
        const auto mesh = objectGeometry(object);
        if (!mesh.empty()) {
            auto bounds = mesh.front().bounds();
            for (const auto& triangle : mesh)
                bounds = bounds.merged(triangle.bounds());
            app.terrainCamera.frame(bounds);
        }
    }
}
} // namespace
void drawObjectProperties(Application& app) {
    try {
        if (app.selectedObject >= 0
            && static_cast<std::size_t>(app.selectedObject) < app.document.objects().size()) {
            const auto index = static_cast<std::size_t>(app.selectedObject);
            auto object = app.document.objects()[index];
            std::array<char, 128> name{};
            std::copy_n(
                object.name.data(), std::min(object.name.size(), name.size() - 1), name.data());
            bool changed = ImGui::InputText("Nom", name.data(), name.size());
            bool active = ImGui::IsItemActive();
            if (changed)
                object.name = name.data();
            float position[3]{}, rotation[3]{}, scale[3]{};
            ImGuizmo::DecomposeMatrixToComponents(
                object.transform.data(), position, rotation, scale);
            changed |= ImGui::DragFloat3("Position", position, .05F);
            active |= ImGui::IsItemActive();
            changed |= ImGui::DragFloat3("Rotation", rotation, .5F);
            active |= ImGui::IsItemActive();
            if (ImGui::Button("Tourner -90 deg")) {
                rotation[2] -= 90;
                changed = true;
            }
            ImGui::SameLine();
            if (ImGui::Button("Tourner +90 deg")) {
                rotation[2] += 90;
                changed = true;
            }
            changed |= ImGui::DragFloat3("Dimensions", scale, .05F, .01F, 1000);
            active |= ImGui::IsItemActive();
            changed |= ImGui::SliderInt(
                "Segments", &object.segments, object.kind == ObjectKind::column ? 3 : 2, 64);
            active |= ImGui::IsItemActive();
            changed |= ImGui::Checkbox("Inclure dans le terrain", &object.enabled);
            int traversal = static_cast<int>(object.traversal);
            if (ImGui::Combo("Franchissement", &traversal, "Aucun\0Escalade\0Echelle\0")) {
                object.traversal = static_cast<ObjectTraversal>(traversal);
                changed = true;
            }
            if (object.traversal != ObjectTraversal::none) {
                changed |= ImGui::DragFloat3("Entree locale", &object.traversalEntry.x, .05F);
                active |= ImGui::IsItemActive();
                changed |= ImGui::DragFloat3("Sortie locale", &object.traversalExit.x, .05F);
                active |= ImGui::IsItemActive();
            }
            if (changed) {
                ImGuizmo::RecomposeMatrixFromComponents(
                    position, rotation, scale, object.transform.data());
                app.document.updateObject(index, object, !app.inspectorEditing);
                app.inspectorEditing = true;
                app.changed();
            }
            if (!active)
                app.inspectorEditing = false;
            objectActions(app, true);
        } else
            ImGui::TextWrapped("Selectionner un objet dans la vue ou dans la liste.");
    } catch (const std::exception& error) {
        app.error = error.what();
    }
}
void drawObjectInspector(Application& app) {
    ImGui::Begin("Calques");
    ImGui::SeparatorText("Outils du terrain");
    ImGui::Checkbox("Grille", &app.grid);
    ImGui::SameLine();
    ImGui::Checkbox("Aimantation", &app.snapEnabled);
    ImGui::Checkbox("Triangles du terrain", &app.terrainWireframe);
    ImGui::SliderFloat("Pas (m)", &app.gridSize, .1F, 5);
    ImGui::Checkbox("Axes locaux", &app.localAxes);
    ImGui::RadioButton("Deplacer [W]", &app.gizmoOperation, 0);
    ImGui::RadioButton("Tourner [E]", &app.gizmoOperation, 1);
    if (app.gizmoOperation == 1)
        ImGui::SliderFloat("Pas d'angle", &app.rotationSnap, 1, 90, "%.0f deg");
    ImGui::RadioButton("Redimensionner [R]", &app.gizmoOperation, 2);
    const bool shortcuts = !ImGui::GetIO().WantTextInput && !ImGui::IsAnyItemActive();
    const bool control = ImGui::GetIO().KeyCtrl;
    try {
        if (!ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))
            objectActions(app, false);
        if ((ImGui::Button("Annuler Ctrl+Z")
             || (shortcuts && control && ImGui::IsKeyPressed(ImGuiKey_Z)))
            && app.document.undo()) {
            app.selectedObject = -1;
            app.changed();
        }
        ImGui::SameLine();
        if ((ImGui::Button("Retablir Ctrl+Y")
             || (shortcuts && control && ImGui::IsKeyPressed(ImGuiKey_Y)))
            && app.document.redo()) {
            app.selectedObject = -1;
            app.changed();
        }
    } catch (const std::exception& error) {
        app.error = error.what();
    }
    ImGui::SeparatorText("Terrain");
    if (ImGui::Button("Selection"))
        app.tool = EditTool::select;
    ImGui::SameLine();
    if (ImGui::Button("Elever"))
        app.tool = EditTool::raise;
    ImGui::SameLine();
    if (ImGui::Button("Creuser"))
        app.tool = EditTool::lower;
    ImGui::SameLine();
    if (ImGui::Button("Aplanir"))
        app.tool = EditTool::flatten;
    if (ImGui::Button("Lisser"))
        app.tool = EditTool::smooth;
    if (app.tool == EditTool::raise || app.tool == EditTool::lower || app.tool == EditTool::flatten
        || app.tool == EditTool::smooth) {
        ImGui::SliderFloat("Rayon pinceau", &app.brushRadius, .25F, 15, "%.2f m");
        ImGui::SliderFloat("Force", &app.brushStrength, .05F, 3);
        if (app.tool == EditTool::flatten)
            ImGui::DragFloat("Altitude cible", &app.brushHeight, .1F);
        ImGui::TextWrapped("Maintenir le clic pour peindre. Une annulation par geste.");
    }
    if (ImGui::Button("Construire la navigation", {-1, 30}))
        app.rebuild();
    if (!app.error.empty())
        ImGui::TextWrapped("%s", app.error.c_str());
    ImGui::End();
}
} // namespace rgn_editor
