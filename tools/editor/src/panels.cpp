#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <imgui.h>
#include <imgui_internal.h>
#include <initializer_list>
#include <set>
#include <string>
#include <utility>

#include <bts_editor/application.h>
#include <bts_editor/file_dialog.h>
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
        static_cast<void>(job.build(document));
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
        static_cast<void>(job.import(pathFromUtf8(path), document.revision));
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
        int pointBudget = static_cast<int>(d.ground.maximumStraightPathPoints);
        if (ImGui::InputInt("Budget points", &pointBudget)) {
            d.ground.maximumStraightPathPoints =
                static_cast<std::size_t>(std::clamp(pointBudget, 2, 1'000'000));
            app.changed();
        }
    } else if (ImGui::SliderFloat("Voxel", &d.voxelSize, .25F, 4, "%.2f m"))
        app.changed();
    if (ImGui::Button("Construire et calculer", {-1, 30}))
        app.rebuild();
    if (!app.runner.current(d))
        ImGui::TextColored({1, .7F, .3F, 1}, "Reconstruction requise");
    drawActorList(app);
    ImGui::End();
}
void layerControls(ViewOptions& view, std::initializer_list<Layer> layers) {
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
        ImGui::Checkbox(layer.name, &view.visible[i]);
        ImGui::PopStyleColor();
        ImGui::TableNextColumn();
        ImGui::PushFont(nullptr, 13);
        ImGui::TextWrapped("%s", layer.explanation);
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
    layerControls(view,
                  {Layer::actors, Layer::path, Layer::corridor, Layer::program, Layer::trails});
    ImGui::SeparatorText("Surface");
    layerControls(view, {Layer::terrain, Layer::regions, Layer::navmesh});
    if (ImGui::CollapsingHeader("Diagnostics detailles"))
        layerControls(view,
                      {Layer::corridorDetails,
                       Layer::wireframe,
                       Layer::vertices,
                       Layer::tiles,
                       Layer::links,
                       Layer::velocity,
                       Layer::avoidance,
                       Layer::bounds,
                       Layer::voxels});
    if (view.show(Layer::regions)) {
        std::set<std::uint32_t> regions;
        if (app.runner.current(app.document))
            for (const auto& polygon :
                 app.runner.groundDebug(app.document.view.selectedActor).polygons)
                regions.insert(polygon.region);
        ImGui::Text("%zu regions", regions.size());
        ImGui::SetNextItemWidth(120);
        ImGui::InputInt("ID (-1 = toutes)", &view.regionFilter);
        view.regionFilter = std::clamp(view.regionFilter, -1, 65535);
        if (!app.runner.current(app.document))
            ImGui::TextWrapped("Reconstruire pour afficher les regions.");
    }
    ImGui::SeparatorText("Runner natif");
    if (app.timelineFrame())
        ImGui::TextDisabled("Bilan du run complet");
    const auto& report = app.runner.report();
    const bool failed = report.failed();
    ImGui::TextColored(failed ? ImVec4{1, .38F, .32F, 1} : ImVec4{1, .8F, .4F, 1},
                       "%s",
                       !app.runner.reportCurrent(app.document) ? "RAPPORT OBSOLETE"
                       : failed                                ? "ECHEC DU TEST"
                                                               : "VALIDATION PARTIELLE");
    ImGui::Text("Navigation : %s", verdictLabel(report.navigation()));
    ImGui::TextDisabled("Corps : Jolt | Cinematique");
    ImGui::Checkbox("Pause au premier echec", &app.pauseOnFailure);
    ImGui::BeginDisabled(app.fileDialog.active() || !app.runner.reportCurrent(app.document));
    if (ImGui::Button("Exporter rapport JSON")) {
        app.playing = false;
        try {
            app.fileDialog.request(FileAction::saveReport, "navigation-report.json");
        } catch (const std::exception& error) {
            app.error = error.what();
        }
    }
    ImGui::EndDisabled();
    ImGui::BeginDisabled(!app.runner.current(app.document));
    if (ImGui::Button(app.playing ? "Pause" : "Lecture")) {
        app.timelineIndex = -1;
        app.replaying = false;
        app.playing = !app.playing;
    }
    ImGui::SameLine();
    if (ImGui::Button("Pas")) {
        app.playing = false;
        app.timelineIndex = -1;
        app.replaying = false;
        static_cast<void>(app.runner.step(app.document));
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset")) {
        app.playing = false;
        app.accumulator = 0;
        app.timelineIndex = -1;
        app.replaying = false;
        static_cast<void>(app.runner.reset(app.document));
    }
    ImGui::EndDisabled();
    ImGui::SliderFloat("Cadence", &app.speed, .1F, 4, "x %.1f");
    ImGui::Text("Temps simule : %.2f s", app.runner.seconds);
    ImGui::Text("Construction : %.3f ms", app.runner.buildMs);
    if (ImGui::TreeNode("Temps de calcul")) {
        ImGui::Text("Import : %.3f ms", app.importMs);
        const auto& timings = app.runner.buildMetrics;
        ImGui::Text("Monde : %.3f ms", timings.groundMs);
        ImGui::Text("Maillages agents : %.3f ms", timings.agentGroundMs);
        ImGui::Text("Debug : %.3f ms", timings.debugMs);
        ImGui::Text("Collision : %.3f ms", timings.collisionMs);
        ImGui::Text("Planification : %.3f ms", timings.planningMs);
        ImGui::TreePop();
    }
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
        ImGui::Text("Etapes : %zu | Cycles : %zu", a.completedLegs, a.completedCycles);
        if (i < report.agents.size() && report.agents[i].failure) {
            const auto& failure = *report.agents[i].failure;
            ImGui::TextColored({1, .38F, .32F, 1}, "ECHEC a %.2f s", failure.seconds);
            ImGui::TextWrapped("%s", failure.explanation.c_str());
        }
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
    drawTimeline(app);
}
} // namespace bts_editor
