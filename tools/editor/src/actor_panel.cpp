#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <imgui.h>
#include <string>

#include <bts_editor/actors/body.h>
#include <bts_editor/application.h>
#include <bts_editor/actors/behavior/behavior.h>
#include <bts_editor/scene/document.h>
#include <bts_editor/scene/editing/scene_edit.h>

#include "beyond_the_stars/motion/trajectory/smoothing_settings.h"
#include "beyond_the_stars/planning/incremental/navigation_compute_backend.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"

namespace bts_editor {
namespace {
void chooseBehavior(Application& app, ActorDefinition& actor, BehaviorKind kind) {
    if (actor.behavior.kind != kind && kind == BehaviorKind::circle)
        actor.behavior.center = actor.start - Vec3{actor.behavior.radius, 0, 0};
    actor.behavior.kind = kind;
    app.changed();
}
} // namespace
void drawActorList(Application& app) {
    ImGui::SeparatorText("Agents");
    for (std::size_t i = 0; i < app.document.actors.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::Selectable(app.document.actors[i].name.c_str(),
                              app.selection == EditTarget::agent
                                  && app.document.view.selectedActor == static_cast<int>(i))
            || ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
            app.document.view.selectedActor = static_cast<int>(i);
            app.selectedObject = -1;
            app.selection = EditTarget::agent;
            if (app.terrainWorkspace) {
                app.popup = EditTarget::agent;
                app.playing = false;
            }
        }
        ImGui::PopID();
    }
    if (app.terrainWorkspace && ImGui::Button("Placer un agent"))
        app.tool = EditTool::agent;
}
void drawScenePopups(Application& app) {
    if (!app.terrainWorkspace) {
        app.popup = EditTarget::none;
        return;
    }
    if (app.popup != EditTarget::none) {
        ImGui::OpenPopup(app.popup == EditTarget::agent ? "Agent" : "Objet");
        app.popup = EditTarget::none;
    }
    drawActorContext(app);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {.5F, .5F});
    ImGui::SetNextWindowSizeConstraints({380, 150}, {520, ImGui::GetIO().DisplaySize.y - 50});
    if (ImGui::BeginPopup("Objet")) {
        ImGui::SeparatorText("Proprietes de l'objet");
        drawObjectProperties(app);
        if (ImGui::Button("Fermer"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
namespace {
void placeFromPopup(Application& app, EditTool tool, int point = -1) {
    app.tool = tool;
    app.pointToPlace = point;
    ImGui::CloseCurrentPopup();
}
} // namespace
void drawActorContext(Application& app) {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {.5F, .5F});
    ImGui::SetNextWindowSizeConstraints({480, 150}, {620, ImGui::GetIO().DisplaySize.y - 50});
    if (!ImGui::BeginPopup("Agent"))
        return;
    if (auto* actor = app.selectedActor()) {
        ImGui::SeparatorText("Proprietes de l'agent");
        ImGui::BeginChild("##properties",
                          {0, std::min(560.F, ImGui::GetIO().DisplaySize.y - 270)},
                          ImGuiChildFlags_None);
        drawActorInspector(app);
        ImGui::EndChild();
        ImGui::SeparatorText("Actions");
        ImGui::Separator();
        if (ImGui::MenuItem("Placer le depart"))
            placeFromPopup(app, EditTool::start);
        if (ImGui::MenuItem("Placer la destination"))
            placeFromPopup(app, EditTool::goal);
        if (ImGui::MenuItem("Ajouter un point de parcours"))
            placeFromPopup(app, EditTool::waypoint);
        if (ImGui::MenuItem("Placer le centre du cercle"))
            placeFromPopup(app, EditTool::center);
        if (ImGui::MenuItem("Calculer et executer")) {
            app.rebuild(true);
            ImGui::CloseCurrentPopup();
        }
        if (ImGui::MenuItem("Supprimer l'agent")) {
            app.document.actors.erase(app.document.actors.begin()
                                      + app.document.view.selectedActor);
            app.document.view.selectedActor = 0;
            app.selection = EditTarget::none;
            app.changed();
            ImGui::CloseCurrentPopup();
        }
    }
    ImGui::EndPopup();
}
void drawActorInspector(Application& app) {
    auto* actor = app.selectedActor();
    if (!actor)
        return;
    std::array<char, 128> name{};
    std::copy_n(actor->name.data(), std::min(actor->name.size(), name.size() - 1), name.data());
    if (ImGui::InputText("Nom", name.data(), name.size()))
        actor->name = name.data();
    if (ImGui::Checkbox("Actif", &actor->enabled))
        app.changed();
    if (ImGui::DragFloat3("Depart", &actor->start.x, .1F))
        app.changed();
    if (ImGui::DragFloat3("Arrivee", &actor->goal.x, .1F))
        app.changed();
    ImGui::SeparatorText("Corps et mouvement");
    int body = static_cast<int>(actor->body);
    if (ImGui::Combo("Corps", &body, "Capsule\0Boite\0")) {
        actor->body = static_cast<BodyKind>(body);
        app.changed();
    }
    if (ImGui::SliderFloat("Rayon", &actor->profile.radius, .1F, 2, "%.2f m"))
        app.changed();
    if (ImGui::SliderFloat("Hauteur", &actor->profile.height, .3F, 4, "%.2f m"))
        app.changed();
    if (ImGui::SliderFloat("Vitesse", &actor->profile.maximumSpeed, .1F, 10, "%.1f m/s"))
        app.changed();
    drawAgentCapabilities(app, *actor);
    drawActorDynamics(app, *actor);
    if (ImGui::CollapsingHeader("Recherche et suivi")) {
        const auto capabilities =
            beyond_the_stars::NavigationEngine::builtinQueryCapabilities(actor->navigationDomain)
                .value_or(beyond_the_stars::QueryCapabilities{});
        using Support = beyond_the_stars::QueryFeatureSupport;
        const bool fineSupported =
            capabilities.support(beyond_the_stars::QueryFeature::retainedFineRouting)
            == Support::supported;
        ImGui::BeginDisabled(!fineSupported);
        if (ImGui::Checkbox("Recherche incrementale", &actor->incremental.useFineGraph)) {
            if (actor->incremental.useFineGraph) {
                actor->query.search.algorithm = beyond_the_stars::SearchAlgorithm::aStar;
                actor->query.search.allowPartial = false;
            }
            app.changed();
        }
        if (actor->incremental.useFineGraph) {
            int repair = static_cast<int>(actor->incremental.algorithm);
            if (ImGui::Combo("Algorithme retenu",
                             &repair,
                             "LPA* inverse (CPU)\0D* Lite (CPU)\0Bellman-Ford par lots\0")) {
                actor->incremental.algorithm =
                    static_cast<beyond_the_stars::IncrementalAlgorithm>(repair);
                if (actor->incremental.algorithm
                    != beyond_the_stars::IncrementalAlgorithm::batchBellmanFord)
                    actor->incremental.computeBackend =
                        beyond_the_stars::NavigationComputeBackend::cpu;
                app.changed();
            }
            ImGui::BeginDisabled(actor->incremental.algorithm
                                 != beyond_the_stars::IncrementalAlgorithm::batchBellmanFord);
            int backend = static_cast<int>(actor->incremental.computeBackend);
            if (ImGui::Combo("Calcul", &backend, "CPU\0Vulkan\0")) {
                actor->incremental.computeBackend =
                    static_cast<beyond_the_stars::NavigationComputeBackend>(backend);
                app.changed();
            }
            ImGui::EndDisabled();
            if (ImGui::Checkbox("Champ partage", &actor->incrementalFlow))
                app.changed();
            const auto quota = [&](const char* label, std::size_t& value) {
                auto input = static_cast<std::uint64_t>(value);
                if (ImGui::InputScalar(label, ImGuiDataType_U64, &input) && input > 0
                    && input <= 1'000'000'000) {
                    value = static_cast<std::size_t>(input);
                    app.changed();
                }
            };
            quota("Noeuds max", actor->incremental.maximumNodes);
            quota("Aretes max", actor->incremental.maximumPortals);
            quota("Expansions max", actor->incremental.maximumExpansions);
        }
        ImGui::EndDisabled();
        int algorithm = static_cast<int>(actor->query.search.algorithm);
        constexpr std::array names{"A*", "Theta*", "Lazy Theta*", "A* cinematique", "Dijkstra"};
        constexpr std::array adaptedNames{
            "A*", "Theta* (A* natif)", "Lazy Theta* (A* natif)", "A* cinematique", "Dijkstra"};
        const auto label = [&](int choice) {
            if (choice < 0 || choice >= static_cast<int>(names.size()))
                return "Invalide";
            return capabilities.support(static_cast<beyond_the_stars::SearchAlgorithm>(choice))
                           == Support::adapted
                       ? adaptedNames[static_cast<std::size_t>(choice)]
                       : names[static_cast<std::size_t>(choice)];
        };
        if (ImGui::BeginCombo("Algorithme", label(algorithm))) {
            for (int choice = 0; choice < static_cast<int>(names.size()); ++choice) {
                const auto support =
                    capabilities.support(static_cast<beyond_the_stars::SearchAlgorithm>(choice));
                ImGui::BeginDisabled(
                    support == Support::unavailable || support == Support::unknown
                    || (actor->incremental.useFineGraph && choice != 0 && choice != 4));
                if (ImGui::Selectable(label(choice), choice == algorithm)) {
                    actor->query.search.algorithm =
                        static_cast<beyond_the_stars::SearchAlgorithm>(choice);
                    app.changed();
                }
                ImGui::EndDisabled();
            }
            ImGui::EndCombo();
        }
        ImGui::BeginDisabled(capabilities.support(beyond_the_stars::QueryFeature::shortcut)
                             != Support::supported);
        if (ImGui::Checkbox("Raccourcir le trajet", &actor->query.postProcessing.shortcutPath))
            app.changed();
        ImGui::EndDisabled();
        auto corridorCells =
            static_cast<std::uint64_t>(actor->query.postProcessing.maximumCorridorCells);
        if (ImGui::InputScalar("Cellules du corridor", ImGuiDataType_U64, &corridorCells)) {
            actor->query.postProcessing.corridor(static_cast<std::size_t>(corridorCells));
            app.changed();
        }
        auto predictionSteps = static_cast<std::uint64_t>(actor->controller.maximumPredictionSteps);
        if (ImGui::InputScalar("Pas de prevision max", ImGuiDataType_U64, &predictionSteps)) {
            actor->controller.predictionSteps(static_cast<std::size_t>(predictionSteps));
            app.changed();
        }
        if (ImGui::SliderFloat("Anticipation",
                               &actor->controller.lookAheadDistance,
                               std::max(.25F, actor->controller.waypointTolerance),
                               std::max(8.F, actor->controller.waypointTolerance),
                               "%.2f m"))
            app.changed();
        if (ImGui::SliderFloat(
                "Distance de freinage", &actor->controller.slowdownDistance, .25F, 8.F, "%.2f m"))
            app.changed();
        if (ImGui::DragFloat(
                "Rayon d'arrivee", &actor->controller.arrivalTolerance, .05F, 0.F, 100.F, "%.2f m"))
            app.changed();
    }
    if (ImGui::CollapsingHeader("Choix du trajet")) {
        auto& routing = actor->controller.motionPlan.routing;
        if (ImGui::DragFloat(
                "Degagement souhaite", &routing.extraClearance, .05F, 0, 100, "%.2f m"))
            app.changed();
        if (ImGui::SliderFloat("Passages larges", &routing.clearanceWeight, 0, 20))
            app.changed();
        if (ImGui::SliderFloat("Eviter les pentes", &routing.slopeWeight, 0, 20))
            app.changed();
        if (ImGui::SliderFloat("Eviter les actions", &routing.actionWeight, 0, 20))
            app.changed();
    }
    if (ImGui::CollapsingHeader("Adaptation au trafic")) {
        auto& traffic = actor->traffic;
        bool changed = ImGui::Checkbox("Reevaluer le trajet", &traffic.enabled);
        changed |= ImGui::InputDouble("Intervalle (s)", &traffic.intervalSeconds);
        changed |= ImGui::InputDouble("Delai entre changements (s)", &traffic.cooldownSeconds);
        changed |= ImGui::InputDouble("Gain minimum (s)", &traffic.minimumGainSeconds);
        changed |= ImGui::InputDouble("Gain relatif (0-1)", &traffic.minimumGainRatio);
        changed |= ImGui::InputFloat("Pas de prevision (s)", &traffic.forecastTimeStep);
        auto steps = static_cast<std::uint64_t>(traffic.maximumForecastSteps);
        if (ImGui::InputScalar("Budget de prevision", ImGuiDataType_U64, &steps)) {
            traffic.maximumForecastSteps = static_cast<std::size_t>(steps);
            changed = true;
        }
        if (!traffic.valid())
            ImGui::TextUnformatted("Parametres invalides");
        if (changed)
            app.changed();
    }
    if (ImGui::CollapsingHeader("Lissage")) {
        auto& smoothing = actor->controller.motionPlan.smoothing;
        using namespace beyond_the_stars;
        int curve = static_cast<int>(smoothingCurve(smoothing.mode));
        int optimizer = static_cast<int>(smoothingOptimizer(smoothing.mode));
        if (ImGui::Combo(
                "Courbe",
                &curve,
                "Polyligne\0Hermite cubique\0Catmull-Rom centripete\0Spline cubique naturelle\0")) {
            smoothing.mode = smoothingMode(static_cast<SmoothingCurve>(curve),
                                           static_cast<SmoothingOptimizer>(optimizer));
            app.changed();
        }
        if (ImGui::Combo("Optimiseur",
                         &optimizer,
                         "Aucun\0Recherche directionnelle\0Descente de gradient\0")) {
            smoothing.mode = smoothingMode(static_cast<SmoothingCurve>(curve),
                                           static_cast<SmoothingOptimizer>(optimizer));
            app.changed();
        }
        if ((optimizer != 0 || curve >= 2)
            && ImGui::DragFloat(
                "Deplacement maximal", &smoothing.maximumKnotOffset, .05F, .01F, 100, "%.2f m"))
            app.changed();
        if (optimizer != 0) {
            if (ImGui::DragFloat(
                    "Marge souhaitee", &smoothing.preferredClearance, .05F, 0, 100, "%.2f m"))
                app.changed();
            if (ImGui::SliderFloat("Virages progressifs", &smoothing.curvatureWeight, 0, 20))
                app.changed();
            if (ImGui::SliderFloat("Centrage", &smoothing.clearanceWeight, 0, 20))
                app.changed();
            int iterations = static_cast<int>(smoothing.iterations);
            if (ImGui::SliderInt("Iterations", &iterations, 1, 64)) {
                smoothing.iterations = static_cast<std::size_t>(iterations);
                app.changed();
            }
        }
        auto& fitting = actor->controller.motionPlan.fitting;
        if (ImGui::SliderFloat("Tangentes", &fitting.tangentScale, 0, 2))
            app.changed();
        if (ImGui::TreeNode("Precision et budgets")) {
            if (ImGui::DragFloat(
                    "Longueur des cordes", &fitting.maximumChordLength, .01F, .001F, 100, "%.3f m"))
                app.changed();
            if (ImGui::DragFloat("Erreur de courbe",
                                 &fitting.maximumCurveDeviation,
                                 .001F,
                                 .00001F,
                                 1,
                                 "%.5f m"))
                app.changed();
            ImGui::TreePop();
        }
    }
    ImGui::SeparatorText("Programme");
    if (ImGui::BeginCombo("Mode",
                          behaviorNames.at(static_cast<std::size_t>(actor->behavior.kind)))) {
        for (std::size_t i = 0; i < behaviorNames.size(); ++i)
            if (ImGui::Selectable(behaviorNames[i],
                                  actor->behavior.kind == static_cast<BehaviorKind>(i)))
                chooseBehavior(app, *actor, static_cast<BehaviorKind>(i));
        ImGui::EndCombo();
    }
    auto& behavior = actor->behavior;
    if (behavior.repeats()) {
        if (ImGui::SliderFloat("Pause", &behavior.pauseSeconds, 0, 10, "%.1f s"))
            app.changed();
        if (ImGui::InputInt("Cycles", &behavior.cycles)) {
            behavior.cycles = std::clamp(behavior.cycles, 0, 100000);
            app.changed();
        }
        ImGui::TextDisabled("0 cycles = sans fin");
    }
    if (behavior.kind == BehaviorKind::circle) {
        if (ImGui::DragFloat3("Centre", &behavior.center.x, .1F))
            app.changed();
        if (ImGui::SliderFloat("Rayon cercle", &behavior.radius, .1F, 50))
            app.changed();
        if (ImGui::SliderInt("Points", &behavior.samples, 3, 128))
            app.changed();
        if (ImGui::Checkbox("Sens horaire", &behavior.clockwise))
            app.changed();
        if (ImGui::Button("Placer le centre"))
            placeFromPopup(app, EditTool::center);
    }
    if (behavior.kind == BehaviorKind::patrol || behavior.kind == BehaviorKind::loop) {
        ImGui::TextWrapped(behavior.kind == BehaviorKind::patrol
                               ? "Points puis retour en sens inverse."
                               : "Points puis retour direct au depart.");
        if (ImGui::Button("Ajouter des points dans la vue"))
            placeFromPopup(app, EditTool::waypoint);
        for (std::size_t i = 0; i < behavior.points.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            ImGui::SetNextItemWidth(-35);
            if (ImGui::DragFloat3("##point", &behavior.points[i].x, .1F))
                app.changed();
            ImGui::SameLine();
            if (ImGui::SmallButton("X")) {
                behavior.points.erase(behavior.points.begin() + static_cast<std::ptrdiff_t>(i));
                app.changed();
                ImGui::PopID();
                break;
            }
            if (ImGui::SmallButton("Replacer dans la vue"))
                placeFromPopup(app, EditTool::waypoint, static_cast<int>(i));
            if (i > 0 && ImGui::SmallButton("Monter")) {
                std::swap(behavior.points[i], behavior.points[i - 1]);
                app.changed();
            }
            ImGui::PopID();
        }
    }
}
} // namespace bts_editor
