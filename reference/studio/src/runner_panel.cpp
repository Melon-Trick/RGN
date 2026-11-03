#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <imgui.h>
#include <limits>

#include <rgn_editor/application.h>
#include <rgn_editor/file_dialog.h>
#include <rgn_editor/panels/cohort_controls.h>
#include <rgn_editor/panels/reservation_cbs_controls.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/scene/reservation_settings.h>

namespace rgn_editor {
namespace {
void direct(Application& app) {
    app.timelineIndex = -1;
    app.replaying = false;
    app.replayAccumulator = 0;
    app.accumulator = 0;
    app.requestedTab = 0;
}
} // namespace
void drawRunnerControls(Application& app) {
    ImGui::BeginDisabled(app.job.active() || !app.runner.current(app.document));
    if (ImGui::Button(app.playing ? "Pause" : "Lecture")) {
        direct(app);
        app.playing = !app.playing;
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(app.runner.intentBusy());
    if (ImGui::Button("Pas")) {
        direct(app);
        app.playing = false;
        static_cast<void>(app.runner.step(app.document));
    }
    ImGui::SameLine();
    ImGui::EndDisabled();
    if (ImGui::Button("Reset")) {
        direct(app);
        app.playing = false;
        if (app.document.formation.enabled)
            app.rebuild(false);
        else
            static_cast<void>(app.runner.reset(app.document));
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(app.job.active() || !app.document.reservationsEnabled
                         || app.runner.actors().empty());
    if (ImGui::Button("Replanifier depuis les poses")) {
        direct(app);
        app.rebuild(false, true);
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::SetNextItemWidth(110);
    ImGui::SliderFloat("Cadence", &app.speed, .1F, 4, "x %.1f");
    if (ImGui::GetContentRegionAvail().x > 520)
        ImGui::SameLine();
    ImGui::Checkbox("Pause au premier echec", &app.pauseOnFailure);
    ImGui::SameLine();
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
    if (app.runner.intentBusy())
        ImGui::TextUnformatted("Calcul de trajectoires...");
    drawAvoidanceMotionControls(app);
    drawArrivalPlacementControls(app);
    drawStationaryCohortControls(app);
    drawFormationControls(app);
    if (ImGui::TreeNodeEx("Memoire des champs",
                          app.document.retainedRoutingBudgetBytes ? ImGuiTreeNodeFlags_DefaultOpen
                                                                  : 0)) {
        auto capacity = static_cast<std::uint64_t>(app.document.retainedRoutingBudgetBytes);
        constexpr std::uint64_t step = 1024ULL * 1024;
        if (ImGui::InputScalar("Plafond (octets)", ImGuiDataType_U64, &capacity, &step)) {
            app.document.retainedRoutingBudgetBytes = static_cast<std::size_t>(capacity);
            ++app.document.revision;
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("0 : sans plafond");
        if (const auto& budget = app.runner.routingBudget())
            ImGui::Text("Champs : %.2f / %.2f Mio",
                        static_cast<double>(budget->used()) / 1048576.0,
                        static_cast<double>(budget->maximum()) / 1048576.0);
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Trafic global")) {
        auto& document = app.document;
        bool changed = ImGui::Checkbox("Collecter les agents", &document.trafficEnabled);
        changed |= ImGui::SliderFloat("Influence (m)", &document.trafficPadding, 0, 10);
        changed |= ImGui::SliderFloat("Cout / metre / agent", &document.trafficPressure, 0, 20);
        changed |=
            ImGui::InputDouble("Intervalle (s)", &document.trafficInterval, .05, .25, "%.2f");
        auto& settings = document.trafficSettings;
        changed |= ImGui::InputDouble("Demi-vie (s)", &settings.halfLifeSeconds, .1, 1, "%.2f");
        changed |= ImGui::InputDouble("Expiration (s)", &settings.expirySeconds, .1, 1, "%.2f");
        changed |= ImGui::SliderFloat("Filtrage", &settings.blendFactor, .01F, 1);
        changed |= ImGui::SliderFloat("Seuil de variation", &settings.deadband, 0, 5);
        changed |= ImGui::InputFloat("Penalite maximale", &settings.maximumPenalty);
        if (ImGui::TreeNode("Arbitrage du groupe reserve")) {
            auto& group = document.groupTraffic;
            changed |= ImGui::Checkbox("Reevaluer le groupe", &group.enabled);
            changed |= ImGui::InputDouble("Intervalle du groupe (s)", &group.intervalSeconds);
            changed |= ImGui::InputDouble("Delai entre changements (s)", &group.cooldownSeconds);
            changed |= ImGui::InputDouble("Gain minimum (s)", &group.minimumGainSeconds);
            changed |= ImGui::InputDouble("Gain relatif (0-1)", &group.minimumGainRatio);
            auto budget = static_cast<std::uint64_t>(group.maximumForecastSteps);
            if (ImGui::InputScalar("Budget de prevision", ImGuiDataType_U64, &budget)) {
                group.maximumForecastSteps = static_cast<std::size_t>(budget);
                changed = true;
            }
            ImGui::Text("Pas physique : %.6f s", Runner::timeStep);
            if (app.runner.trafficBusy())
                ImGui::TextUnformatted("Comparaison en cours");
            if (!group.valid())
                ImGui::TextUnformatted("Parametres invalides");
            ImGui::TreePop();
        }
        ImGui::Text("Collectes : %zu", app.runner.trafficCollections);
        if (changed) {
            app.changed();
        }
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Reservations temporelles")) {
        auto& document = app.document;
        bool changed = ImGui::Checkbox("Reserver les trajets", &document.reservationsEnabled);
        changed |= ImGui::Checkbox("Recaler le groupe", &document.reservationAutomaticRecovery);
        changed |= ImGui::Checkbox("Freiner si conflit", &document.reservationBrakeOnConflict);
        changed |= ImGui::Checkbox("Recalage en freinage", &document.reservationRecovery.braking);
        changed |= ImGui::Checkbox("Decaler les departs apres arret",
                                   &document.reservationRecovery.delayDeparture);
        int algorithm =
            document.reservationRouteCatalogEnabled ? 2
            : document.reservationRecovery.algorithm == rgn::NavigationReservationAlgorithm::cbs
                ? 1
                : 0;
        if (ImGui::Combo("Coordination",
                         &algorithm,
                         "Priorites\0CBS - departs physiques\0CBS - catalogue de routes\0")) {
            document.reservationRecovery.strategy(
                algorithm > 0 ? rgn::NavigationReservationAlgorithm::cbs
                              : rgn::NavigationReservationAlgorithm::priority);
            document.reservationRouteCatalogEnabled = algorithm == 2;
            changed = true;
        }
        if (document.reservationRouteCatalogEnabled) {
            int generator = static_cast<int>(document.reservationRouteCatalog.algorithm);
            if (ImGui::Combo("Alternatives",
                             &generator,
                             "Exclusions spatiales\0Sous-regions d'arrivee Ground\0")) {
                document.reservationRouteCatalog.strategy(
                    static_cast<rgn::NavigationReservationRouteAlgorithm>(generator));
                changed = true;
            }
            if (document.reservationRouteCatalog.algorithm
                == rgn::NavigationReservationRouteAlgorithm::spatialExclusion)
                changed |= ImGui::InputFloat("Rayon de detour (m)",
                                             &document.reservationRouteCatalog.exclusionRadius);
            else
                ImGui::TextWrapped(
                    "Places dans la region d'arrivee ; precision des waypoints des acteurs.");
            const auto& catalog = app.runner.reservationCatalog;
            ImGui::Text("Routes : %zu / %zu | cout %.2f s",
                        catalog.preparedRoutes,
                        catalog.fineQueries,
                        catalog.catalog.metrics.totalArrivalSeconds);
            ImGui::Text("Membres prepares : %zu | points : %zu",
                        catalog.preparation.preparedAgents,
                        catalog.preparation.suppliedPoints);
            if (catalog.preparation.pointLimited)
                ImGui::TextWrapped("Alternatives limitees par le plafond de points.");
        }
        changed |= drawReservationCbsSearchControls(document.reservationRecovery.cbsSettings);
        changed |= drawReservationCbsBudgetControls(document.reservationRecovery.cbsSettings);
        changed |= ImGui::Checkbox("Execution reservee collective exacte",
                                   &document.reservedExecution.enabled);
        if (document.reservedExecution.enabled)
            ImGui::TextWrapped("Trajets simples reserves, physique cinematique exacte ; "
                               "sans recalage, trafic ou intentions cooperatives.");
        auto continuationBytes =
            static_cast<std::uint64_t>(document.reservedExecution.maximumWorkspaceBytes);
        if (ImGui::InputScalar(
                "Memoire continuation (0 : sans plafond)", ImGuiDataType_U64, &continuationBytes)) {
            document.reservedExecution.maximumWorkspaceBytes =
                static_cast<std::size_t>(continuationBytes);
            changed = true;
        }
        changed |= ImGui::InputDouble("Delai mural d'autorisation (s, 0 : sans echeance)",
                                      &document.reservedExecution.maximumSeconds);
        const auto execution = app.runner.reservedExecutionAudit();
        if (execution.retained) {
            ImGui::Text("Frames reservees : %zu autorisees / %zu appliquees",
                        execution.execution.steps,
                        execution.appliedFrames);
            ImGui::BeginDisabled(!execution.execution.active);
            if (ImGui::Button("Revoquer execution reservee"))
                app.runner.revokeReservedExecution();
            ImGui::EndDisabled();
        }
        ImGui::BeginDisabled(execution.retained);
        if (ImGui::Button("Reprendre / recaler"))
            app.runner.requestReservationRecovery();
        ImGui::SameLine();
        if (ImGui::Button("Freiner le groupe"))
            app.runner.requestReservationRecovery(true);
        ImGui::EndDisabled();
        ImGui::Text("Recalages : %zu / %zu | %.2f ms",
                    app.runner.reservationRecoverySuccesses,
                    app.runner.reservationRecoveryAttempts,
                    app.runner.reservationRecoveryMs);
        changed |= ImGui::SliderFloat(
            "Marge de suivi (m)", &document.reservationRecovery.trackingMargin, 0, 1);
        changed |= ImGui::InputDouble("Occupation a l'arrivee (s)",
                                      &document.reservationRecovery.goalHoldSeconds,
                                      1,
                                      10,
                                      "%.2f");
        changed |= ImGui::InputDouble(
            "Pas d'attente (s)", &document.reservationDelayStepSeconds, 0, 0, "%.6f");
        if (const auto timing = reservationSettings(document))
            ImGui::Text("Attente configuree max : %.3f s",
                        static_cast<double>(timing->maximumDelaySteps) * timing->delayStepSeconds);
        else
            ImGui::TextUnformatted("Configuration d'attente invalide");
        const struct {
            const char* label;
            std::size_t* value;
        } limits[]{
            {"Routes par agent max", &document.reservationRouteCatalog.maximumRoutes},
            {"Memoire catalogue max (octets)", &document.reservationRouteCatalog.maximumBytes},
            {"Pas de prevision max", &document.reservationRecovery.maximumSteps},
            {"Attente max (pas)", &document.reservationDelaySteps},
            {"Ordres de priorite max", &document.reservationRecovery.maximumPriorityOrders},
            {"Agents reserves max", &document.reservationRecovery.maximumAgents},
            {"Points reserves max", &document.reservationRecovery.maximumPoints},
            {"Memoire CBS max (octets)", &document.reservationRecovery.cbsSettings.maximumBytes}};
        for (const auto& limit : limits) {
            auto value = static_cast<std::uint64_t>(*limit.value);
            if (ImGui::InputScalar(limit.label, ImGuiDataType_U64, &value)
                && value <= std::numeric_limits<std::size_t>::max()) {
                *limit.value = static_cast<std::size_t>(value);
                changed = true;
            }
        }
        if (changed)
            app.changed();
        ImGui::TreePop();
    }
}
void drawRunnerReport(Application& app) {
    const auto& report = app.runner.report();
    if (!app.runner.reportCurrent(app.document))
        ImGui::TextColored({1, .7F, .3F, 1}, "Rapport obsolete : reconstruire");
    ImGui::TextColored(report.failed() ? ImVec4{1, .38F, .32F, 1} : ImVec4{.3F, .85F, .7F, 1},
                       "Navigation : %s",
                       verdictLabel(report.navigation()));
    if (app.timelineFrame())
        ImGui::TextDisabled("Bilan du run complet");
    if (ImGui::BeginTable(
            "##agents", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        for (const auto* column :
             {"Agent", "Etat", "Calcul / longueur", "Etapes / cycles", "Echec"})
            ImGui::TableSetupColumn(column);
        ImGui::TableHeadersRow();
        for (std::size_t i = 0; i < app.runner.actors().size(); ++i) {
            const auto& actor = app.runner.actors()[i];
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            if (app.runner.reportCurrent(app.document) && i < app.document.actors.size())
                ImGui::TextUnformatted(app.document.actors[i].name.c_str());
            else
                ImGui::Text("#%zu", i + 1);
            ImGui::TableNextColumn();
            ImGui::TextWrapped("%s", actor.status.c_str());
            ImGui::TableNextColumn();
            ImGui::Text(
                "%.3f ms / %.2f m", actor.queryMs, static_cast<double>(actor.route.path.length));
            ImGui::TableNextColumn();
            ImGui::Text("%zu / %zu", actor.completedLegs, actor.completedCycles);
            ImGui::TableNextColumn();
            if (i < report.agents.size() && report.agents[i].failure) {
                const auto& failure = *report.agents[i].failure;
                ImGui::TextColored({1, .38F, .32F, 1}, "%.2f s", failure.seconds);
                ImGui::TextWrapped("%s", failure.explanation.c_str());
            }
        }
        ImGui::EndTable();
    }
    if (!report.error.empty())
        ImGui::TextWrapped("%s", report.error.c_str());
}
void drawRunnerMetrics(const Application& app) {
    if (!ImGui::BeginTable("##metrics", 2, ImGuiTableFlags_RowBg))
        return;
    const auto metric = [](const char* name, double value, const char* unit) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(name);
        ImGui::TableNextColumn();
        ImGui::Text("%.3f %s", value, unit);
    };
    const auto& timings = app.runner.buildMetrics;
    const auto* history = app.timelineFrame();
    metric("Temps simule", history ? history->seconds : app.runner.seconds, "s");
    metric("Construction", app.runner.buildMs, "ms");
    metric("Import", app.importMs, "ms");
    metric("Navmesh", timings.groundMs, "ms");
    metric("Volume 3D", timings.volumeMs, "ms");
    metric("Maillages agents", timings.agentGroundMs, "ms");
    metric("Debug", timings.debugMs, "ms");
    metric("Collision", timings.collisionMs, "ms");
    metric("Planification", timings.planningMs, "ms");
    metric("Dernier pas", app.runner.stepMs, "ms");
    metric("Image", 1000.F / ImGui::GetIO().Framerate, "ms");
    metric("Frequence", ImGui::GetIO().Framerate, "FPS");
    if (std::isfinite(app.runner.minimumSeparation))
        metric("Separation minimale", app.runner.minimumSeparation, "m");
    metric("Pas refuses", static_cast<double>(app.runner.blockedSteps), "");
    const auto selected = static_cast<std::size_t>(app.document.view.selectedActor);
    if (selected < app.runner.actors().size() && (!history || selected < history->actors.size())) {
        const auto& actor = app.runner.actors()[selected];
        const auto* previous = history ? &history->actors[selected] : nullptr;
        if (previous ? previous->trafficChecks : actor.trafficChecks) {
            const auto& result = previous ? previous->traffic : actor.trafficResult;
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Trafic de l'agent");
            ImGui::TableNextColumn();
            ImGui::Text("#%zu", selected + 1);
            metric("Arbitrage trafic", previous ? previous->trafficMs : actor.trafficMs, "ms");
            metric(
                "Changements de trajet",
                static_cast<double>(previous ? previous->trafficSwitches : actor.trafficSwitches),
                "");
            metric("Score trajet actif", result.currentSeconds, "s");
            metric("Score candidat", result.candidateSeconds, "s");
        }
    }
    ImGui::EndTable();
}
} // namespace rgn_editor
