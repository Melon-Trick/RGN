#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <imgui.h>
#include <imgui_internal.h>
#include <set>
#include <string>

#include <bts_editor/application.h>

#include "bts_editor/document.h"
#include "btscase_importer.h"

namespace bts_editor {
void Application::changed() {
    ++document.revision;
    playing = false;
    accumulator = 0;
}
void Application::rebuild() {
    playing = false;
    accumulator = 0;
    try {
        if (!runner.rebuild(document))
            error = runner.message;
        else
            error.clear();
    } catch (const std::exception& e) {
        error = e.what();
    }
}
void Application::open(const std::string& path) {
    try {
        selectedObject = -1;
        gizmoEditing = false;
        inspectorEditing = false;
        document = std::filesystem::path(path).extension() == ".btscase"
                       ? bts_minecraft::importReplayCase(path)
                       : loadDocument(path);
        if (!document.objects().empty())
            selectedObject = 0;
        changed();
        camera.frame(document.geometryBounds());
        terrainCamera.frame(document.geometryBounds());
        rebuild();
    } catch (const std::exception& e) {
        error = e.what();
    }
}
namespace {
void layout() {
    const auto id = ImGui::DockSpaceOverViewport(
        0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
    static bool initialized = false;
    if (initialized)
        return;
    initialized = true;
    if (ImGui::DockBuilderGetNode(id)->ChildNodes[0])
        return;
    auto center = id;
    const auto left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, .23F, nullptr, &center);
    const auto right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, .27F, nullptr, &center);

    ImGui::DockBuilderDockWindow("Scene", left);
    ImGui::DockBuilderDockWindow("Calques", right);
    ImGui::DockBuilderDockWindow("Espace 3D", center);
    ImGui::DockBuilderFinish(id);
}
void scenePanel(Application& app) {
    auto& d = app.document;
    ImGui::Begin("Scene");
    ImGui::TextUnformatted("BEYOND THE STARS");
    ImGui::TextDisabled("Navigation Studio");
    ImGui::SeparatorText("Projet");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint(
        "##file", "Scene JSON / terrain OBJ", app.filePath.data(), app.filePath.size());
    if (ImGui::Button("Importer"))
        app.open(app.filePath.data());
    ImGui::SameLine();
    if (ImGui::Button("Enregistrer")) {
        try {
            saveDocument(d, app.filePath.data());
            app.error.clear();
        } catch (const std::exception& e) {
            app.error = e.what();
        }
    }
    if (app.terrainWorkspace) {
        drawObjectPalette(app);
        ImGui::SeparatorText("Terrain");
        int resolution = static_cast<int>(d.procedural.terrain.resolution);
        if (ImGui::SliderInt("Resolution", &resolution, 9, 129))
            d.procedural.terrain.resolution = static_cast<std::size_t>(resolution);
        ImGui::SliderFloat("Amplitude", &d.procedural.terrain.amplitude, 0, 20, "%.1f m");
        ImGui::SliderFloat("Pas terrain", &d.procedural.terrain.cellSize, .25F, 4.F, "%.2f m");
        if (ImGui::Button("Generer")) {
            try {
                d.generate();
                app.changed();
                app.camera.frame(d.geometryBounds());
                app.terrainCamera.frame(d.geometryBounds());
            } catch (const std::exception& e) {
                app.error = e.what();
            }
        }

        if (app.tool == 3 || app.tool == 4) {
            ImGui::SliderFloat("Rayon pinceau", &app.brushRadius, .25F, 15, "%.2f m");
            ImGui::SliderFloat("Force", &app.brushStrength, .05F, 3, "%.2f m");
        }
        ImGui::End();
        return;
    }
    ImGui::Combo("Outil", &app.tool, "Selection\0Depart\0Arrivee\0");
    ImGui::SeparatorText("Navigation");
    if (ImGui::Checkbox("Ground (sinon volume 3D)", &d.groundMode))
        app.changed();
    if (d.groundMode) {
        if (ImGui::SliderFloat("Cellule nav", &d.ground.cellSize, .1F, 2, "%.2f m"))
            app.changed();
        bool links = d.ground.maximumGeneratedLinks != 0;
        if (ImGui::Checkbox("Generer sauts / chutes", &links)) {
            d.ground.maximumGeneratedLinks = links ? 256 : 0;
            app.changed();
        }
    } else if (ImGui::SliderFloat("Voxel", &d.voxelSize, .25F, 4, "%.2f m"))
        app.changed();
    if (ImGui::Button("Construire et calculer", {-1, 30}))
        app.rebuild();
    if (!app.runner.current(d))
        ImGui::TextColored({1, .7F, .3F, 1}, "Reconstruction requise");
    ImGui::SeparatorText("Acteurs");
    for (std::size_t i = 0; i < d.actors.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::Selectable(d.actors[i].name.c_str(),
                              d.view.selectedActor == static_cast<int>(i)))
            d.view.selectedActor = static_cast<int>(i);
        ImGui::PopID();
    }
    if (ImGui::Button("Ajouter") && d.actors.size() < 128) {
        ActorDefinition actor = d.actors.empty() ? ActorDefinition{} : d.actors.front();
        std::swap(actor.start, actor.goal);
        actor.start.y += static_cast<float>(d.actors.size()) * .9F;
        actor.name = "Acteur " + std::to_string(d.actors.size() + 1);
        d.actors.push_back(actor);
        d.view.selectedActor = static_cast<int>(d.actors.size() - 1);
        app.changed();
    }
    ImGui::SameLine();
    if (ImGui::Button("Retirer") && !d.actors.empty()) {
        d.actors.erase(d.actors.begin() + d.view.selectedActor);
        d.view.selectedActor = 0;
        app.changed();
    }
    if (!d.actors.empty()) {
        auto& actor = d.actors.at(static_cast<std::size_t>(d.view.selectedActor));
        if (ImGui::Checkbox("Actif", &actor.enabled))
            app.changed();
        if (ImGui::DragFloat3("Depart", &actor.start.x, .1F))
            app.changed();
        if (ImGui::DragFloat3("Arrivee", &actor.goal.x, .1F))
            app.changed();
        if (ImGui::SliderFloat("Rayon", &actor.profile.radius, .1F, 2, "%.2f m"))
            app.changed();
        if (ImGui::SliderFloat("Vitesse", &actor.profile.maximumSpeed, .1F, 10, "%.1f m/s"))
            app.changed();
    }
    ImGui::End();
}
void layerPanel(Application& app) {
    auto& view = app.document.view;
    ImGui::Begin("Calques");
    if (ImGui::Button("Tout"))
        view.visible.fill(true);
    ImGui::SameLine();
    if (ImGui::Button("Rien"))
        view.visible.fill(false);
    ImGui::SameLine();
    if (ImGui::Button("Defaut"))
        view = ViewOptions{};
    ImGui::Checkbox("Acteur selectionne seulement", &view.selectedActorOnly);
    ImGui::Checkbox("Voir a travers (debug)", &view.xray);
    for (std::size_t i = 0; i < layerDefinitions.size(); ++i) {
        const auto& layer = layerDefinitions[i];
        ImGui::PushID(static_cast<int>(i));
        ImGui::ColorButton("##color",
                           {layer.color[0], layer.color[1], layer.color[2], 1},
                           ImGuiColorEditFlags_NoTooltip,
                           {12, 12});
        ImGui::SameLine();
        ImGui::Checkbox(layer.name, &view.visible[i]);
        ImGui::SameLine(150);
        ImGui::PushFont(nullptr, 13);
        ImGui::TextWrapped("%s", layer.explanation);
        ImGui::PopFont();
        ImGui::PopID();
    }
    if (view.show(Layer::regions)) {
        std::set<std::uint32_t> regions;
        if (app.runner.current(app.document))
            for (const auto& polygon : app.runner.groundDebug().polygons)
                regions.insert(polygon.region);
        ImGui::Text("%zu regions | ID local au provider", regions.size());
        ImGui::SetNextItemWidth(120);
        ImGui::InputInt("Region (-1 = toutes)", &view.regionFilter);
        view.regionFilter = std::clamp(view.regionFilter, -1, 65535);
        if (!app.runner.current(app.document))
            ImGui::TextWrapped("Reconstruire pour afficher les regions.");
    }
    ImGui::SeparatorText("Runner natif");
    ImGui::BeginDisabled(!app.runner.current(app.document));
    if (ImGui::Button(app.playing ? "Pause" : "Lecture"))
        app.playing = !app.playing;
    ImGui::SameLine();
    if (ImGui::Button("Pas")) {
        app.playing = false;
        static_cast<void>(app.runner.step(app.document));
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset")) {
        app.playing = false;
        app.accumulator = 0;
        static_cast<void>(app.runner.reset(app.document));
    }
    ImGui::EndDisabled();
    ImGui::SliderFloat("Cadence", &app.speed, .1F, 4, "x %.1f");
    ImGui::Text("Temps simule : %.2f s", app.runner.seconds);
    ImGui::Text("Construction : %.3f ms", app.runner.buildMs);
    ImGui::Text("Dernier pas : %.3f ms", app.runner.stepMs);
    ImGui::Text(
        "Image : %.2f ms | %.0f FPS", 1000.F / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
    if (std::isfinite(app.runner.minimumSeparation))
        ImGui::Text("Separation min. : %.3f m", app.runner.minimumSeparation);
    ImGui::Text("Pas refuses : %zu", app.runner.blockedSteps);
    ImGui::TextWrapped("%s", app.runner.message.c_str());
    for (std::size_t i = 0; i < app.runner.actors().size(); ++i) {
        const auto& a = app.runner.actors()[i];
        ImGui::Text(
            "#%zu | %.3f ms | %.2f m", i + 1, a.queryMs, static_cast<double>(a.route.path.length));
        ImGui::TextWrapped("%s", a.status.c_str());
    }
    if (!app.error.empty())
        ImGui::TextWrapped("Erreur : %s", app.error.c_str());
    ImGui::End();
}
} // namespace
void drawPanels(Application& app) {
    layout();
    scenePanel(app);
    if (app.terrainWorkspace)
        drawObjectInspector(app);
    else
        layerPanel(app);
    drawViewport(app);
}
} // namespace bts_editor
