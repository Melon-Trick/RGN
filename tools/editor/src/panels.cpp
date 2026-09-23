#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <imgui.h>
#include <imgui_internal.h>
#include <initializer_list>
#include <string>
#include <utility>

#include <bts_editor/application.h>
#include <bts_editor/file_dialog.h>
#include <bts_editor/inspection_view.h>
#include <bts_editor/run_report.h>
#include <bts_editor/scene_edit.h>

#include "bts_editor/document.h"

namespace bts_editor {
void Application::rebuild(bool play) {
    if (job.active())
        return;
    playing = false;
    accumulator = 0;
    timelineIndex = -1;
    replaying = false;
    try {
        playAfterBuild = play;
        static_cast<void>(job.build(document, runner.motionModels()));
        error.clear();
    } catch (const std::exception& e) {
        error = e.what();
    }
}
void Application::open(const std::string& path) {
    if (job.active())
        return;
    try {
        playing = replaying = false;
        playAfterBuild = false;
        static_cast<void>(job.import(pathFromUtf8(path), document.revision, runner.motionModels()));
        error.clear();
    } catch (const std::exception& e) {
        error = e.what();
    }
}
void Application::pollJob() {
    auto prepared = job.poll();
    if (!prepared)
        return;
    if (prepared->revision != document.revision) {
        playAfterBuild = false;
        return;
    }
    error = prepared->error;
    if (!prepared->runner) {
        playAfterBuild = false;
        return;
    }
    if (prepared->imported) {
        selectedObject = -1;
        selection = EditTarget::none;
        drag = {};
        popup = EditTarget::none;
        gizmoEditing = false;
        inspectorEditing = false;
        document = std::move(*prepared->imported);
        if (!document.objects().empty())
            selectedObject = 0;
        camera.frame(document.geometryBounds());
        terrainCamera.frame(document.geometryBounds());
    }
    runner = std::move(*prepared->runner);
    importMs = prepared->importMs;
    accumulator = 0;
    timelineIndex = -1;
    playing = playAfterBuild && !runner.report().failed();
    playAfterBuild = false;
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
    const auto bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, .24F, nullptr, &center);

    ImGui::DockBuilderDockWindow("Scene", left);
    ImGui::DockBuilderDockWindow("Calques", right);
    ImGui::DockBuilderDockWindow("Espace 3D", center);
    ImGui::DockBuilderDockWindow("Chronologie", bottom);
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
    ImGui::BeginDisabled(app.fileDialog.active() || app.job.active());
    const bool importing = ImGui::Button("Importer");
    ImGui::SameLine();
    const bool saving = ImGui::Button("Enregistrer");
    ImGui::EndDisabled();
    if (app.job.active())
        ImGui::TextDisabled("Preparation en cours...");
    try {
        if (importing || saving) {
            app.playing = false;
            app.fileDialog.request(importing ? FileAction::importScene : FileAction::saveScene,
                                   pathFromUtf8(app.filePath.data()));
        }
        if (const auto selection = app.fileDialog.poll()) {
            const auto utf8 = selection->path.u8string();
            const std::string path(utf8.begin(), utf8.end());
            if (selection->action == FileAction::importScene)
                app.open(path);
            else if (selection->action == FileAction::saveReport) {
                saveRunReport(d, app.runner, selection->path);
                app.error.clear();
            } else {
                saveDocument(d, selection->path);
                app.error.clear();
            }
            if (selection->action != FileAction::saveReport) {
                std::fill(app.filePath.begin(), app.filePath.end(), '\0');
                std::copy_n(path.data(),
                            std::min(path.size(), app.filePath.size() - 1),
                            app.filePath.data());
            }
        }
    } catch (const std::exception& error) {
        app.error = error.what();
    }
    if (!app.error.empty())
        ImGui::TextWrapped("Erreur : %s", app.error.c_str());
    if (app.terrainWorkspace) {
        drawObjectPalette(app);
        drawActorList(app);
        ImGui::SeparatorText("Terrain");
        int resolution = static_cast<int>(d.procedural.terrain.resolution);
        if (ImGui::SliderInt("Resolution", &resolution, 9, 129))
            d.procedural.terrain.resolution = static_cast<std::size_t>(resolution);
        ImGui::SliderFloat("Amplitude", &d.procedural.terrain.amplitude, 0, 20, "%.1f m");
        ImGui::SliderFloat("Pas terrain", &d.procedural.terrain.cellSize, .25F, 4.F, "%.2f m");
        if (ImGui::CollapsingHeader("Relief avance")) {
            auto& terrain = d.procedural.terrain;
            ImGui::DragFloat("Altitude", &terrain.baseHeight, .1F);
            ImGui::SliderFloat("Frequence", &terrain.frequency, .001F, .5F, "%.3f");
            int octaves = static_cast<int>(terrain.octaves);
            if (ImGui::SliderInt("Octaves", &octaves, 1, 8))
                terrain.octaves = static_cast<std::size_t>(octaves);
            ImGui::SliderFloat("Persistance", &terrain.persistence, .05F, .95F);
            ImGui::InputScalar("Graine", ImGuiDataType_U64, &d.procedural.seed);
            if (ImGui::Button("Terrain plat"))
                terrain.amplitude = 0;
        }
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

        ImGui::End();
        return;
    }
    ImGui::SeparatorText("Navigation");
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .52F);
    if (ImGui::TreeNodeEx("Sol", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::SliderFloat("Cellule nav", &d.ground.cellSize, .1F, 2, "%.2f m"))
            app.changed();
        bool links = d.ground.maximumGeneratedLinks != 0;
        if (ImGui::Checkbox("Generer sauts / chutes", &links)) {
            d.ground.maximumGeneratedLinks = links ? 256 : 0;
            app.changed();
        }
        int pointBudget = static_cast<int>(d.ground.maximumStraightPathPoints);
        if (ImGui::InputInt("Budget points", &pointBudget)) {
            d.ground.maximumStraightPathPoints =
                static_cast<std::size_t>(std::clamp(pointBudget, 2, 1'000'000));
            app.changed();
        }
        ImGui::TreePop();
    }
    int inspectionCells =
        static_cast<int>(std::min<std::size_t>(d.ground.maximumInspectionCells, 1'000'000));
    if (ImGui::InputInt("Cellules debug", &inspectionCells)) {
        d.ground.maximumInspectionCells =
            static_cast<std::size_t>(std::clamp(inspectionCells, 0, 1'000'000));
        ++d.revision;
    }
    if (ImGui::TreeNode("Limites d'inspection")) {
        const struct {
            const char* label;
            std::size_t* value;
        } limits[]{{"Primitives", &d.inspection.maximumPrimitives},
                   {"Travail", &d.inspection.maximumWorkItems},
                   {"Memoire temporaire (octets)", &d.inspection.maximumScratchBytes}};
        for (const auto& limit : limits) {
            auto value = static_cast<std::uint64_t>(*limit.value);
            if (ImGui::InputScalar(limit.label, ImGuiDataType_U64, &value)) {
                *limit.value = static_cast<std::size_t>(value);
                ++d.revision;
            }
        }
        ImGui::TreePop();
    }
    if (ImGui::SliderFloat("Voxel 3D", &d.voxelSize, .25F, 4, "%.2f m"))
        app.changed();
    ImGui::PopItemWidth();
    if (ImGui::Button("Construire et calculer", {-1, 30}))
        app.rebuild();
    if (!app.runner.current(d))
        ImGui::TextColored({1, .7F, .3F, 1}, "Reconstruction requise");
    drawActorList(app);
    ImGui::End();
}
void layerControls(Application& app, std::initializer_list<Layer> layers) {
    auto& view = app.document.view;
    if (!ImGui::BeginTable("##layers", 2, ImGuiTableFlags_SizingStretchProp))
        return;
    ImGui::TableSetupColumn("Calque", ImGuiTableColumnFlags_WidthStretch, 1);
    ImGui::TableSetupColumn("Signification", ImGuiTableColumnFlags_WidthStretch, 1.1F);
    for (const auto value : layers) {
        const auto i = static_cast<std::size_t>(value);
        const auto& layer = layerDefinitions[i];
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::PushID(static_cast<int>(i));
        ImGui::PushStyleColor(ImGuiCol_CheckMark,
                              {layer.color[0], layer.color[1], layer.color[2], 1});
        const bool available = layerAvailable(app.runner, app.document, value);
        ImGui::BeginDisabled(!available);
        ImGui::Checkbox(layer.name, &view.visible[i]);
        ImGui::EndDisabled();
        ImGui::PopStyleColor();
        ImGui::TableNextColumn();
        ImGui::PushFont(nullptr, 13);
        ImGui::TextWrapped("%s",
                           available                          ? layer.explanation
                           : app.runner.current(app.document) ? "Indisponible pour cette selection"
                                                              : "Reconstruire la navigation");
        if (available && layerTruncated(app.runner, view, value))
            ImGui::TextColored({1, .7F, .3F, 1}, "Capture partielle");
        ImGui::PopFont();
        ImGui::PopID();
    }
    ImGui::EndTable();
}
void layerPanel(Application& app) {
    auto& view = app.document.view;
    ImGui::Begin("Calques");
    if (ImGui::Button("Trajets"))
        view.applyPreset(ViewPreset::navigation);
    ImGui::SameLine();
    if (ImGui::Button("Regions"))
        view.applyPreset(ViewPreset::regions);
    ImGui::SameLine();
    if (ImGui::Button("Maillage"))
        view.applyPreset(ViewPreset::mesh);
    ImGui::Checkbox("Trajet de l'agent selectionne", &view.selectedActorOnly);
    ImGui::Checkbox("Voir a travers (debug)", &view.xray);
    ImGui::SeparatorText("Navigation");
    layerControls(
        app,
        {Layer::actors, Layer::curve, Layer::path, Layer::corridor, Layer::program, Layer::trails});
    ImGui::SeparatorText("Surface");
    layerControls(app, {Layer::terrain, Layer::regions, Layer::navmesh});
    if (ImGui::CollapsingHeader("Diagnostics detailles"))
        layerControls(app,
                      {Layer::corridorDetails,
                       Layer::wireframe,
                       Layer::vertices,
                       Layer::tiles,
                       Layer::links,
                       Layer::velocity,
                       Layer::avoidance,
                       Layer::traffic,
                       Layer::dynamics,
                       Layer::bounds,
                       Layer::voxels});
    if (view.show(Layer::regions)) {
        ImGui::SetNextItemWidth(120);
        ImGui::InputInt("ID (-1 = toutes)", &view.regionFilter);
        view.regionFilter = std::max(view.regionFilter, -1);
        if (!app.runner.current(app.document))
            ImGui::TextWrapped("Reconstruire pour afficher les regions.");
    }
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
    drawTimeline(app);
}
} // namespace bts_editor
