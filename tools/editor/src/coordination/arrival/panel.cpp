#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <imgui.h>
#include <string>
#include <utility>
#include <vector>

#include <rgn_editor/application.h>
#include <rgn_editor/coordination/arrival/placement.h>
#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/panels/incremental_controls.h>
#include <rgn_editor/panels/movement_prediction_options.h>
namespace rgn_editor {
namespace {
const char* phaseName(RestedRetargetPhase phase) noexcept {
    switch (phase) {
        case RestedRetargetPhase::idle:
            return "En attente des regions";
        case RestedRetargetPhase::braking:
            return "Freinage";
        case RestedRetargetPhase::published:
            return "Plans installes";
    }
    return "Indisponible";
}
const char* resultName(rgn::PathStatus status) noexcept {
    switch (status) {
        case rgn::PathStatus::success:
            return "Disponible";
        case rgn::PathStatus::budgetExceeded:
            return "Budget atteint";
        case rgn::PathStatus::cancelled:
            return "Annule";
        case rgn::PathStatus::timedOut:
            return "Echeance atteinte";
        case rgn::PathStatus::staleVolume:
            return "Source modifiee";
        case rgn::PathStatus::invalidRequest:
            return "Configuration non prise en charge";
        default:
            return "Aucune proposition admissible";
    }
}
const char* preparationName(rgn::MovementPreparationStatus status) noexcept {
    using rgn::MovementPreparationStatus;
    switch (status) {
        case MovementPreparationStatus::success:
            return "Prevision complete";
        case MovementPreparationStatus::noPath:
            return "Aucun mouvement admissible";
        case MovementPreparationStatus::invalidRequest:
            return "Demande invalide";
        case MovementPreparationStatus::budgetExceeded:
            return "Quota atteint";
        case MovementPreparationStatus::staleSource:
            return "Source modifiee";
        case MovementPreparationStatus::cancelled:
            return "Annule";
        case MovementPreparationStatus::timedOut:
            return "Echeance atteinte";
        case MovementPreparationStatus::unsupportedPlan:
            return "Plan non pris en charge";
        case MovementPreparationStatus::unclassifiedRefusal:
            return "Refus de support non classe";
    }
    return "Resultat inconnu";
}
bool drawPredictionGrants(ArrivalPlacementPolicy& policy) {
    bool changed{};
    ImGui::TextWrapped("Preparer le mouvement uniquement avec les comportements coches. "
                       "Sans choix, le comportement historique est conserve.");
    for (const auto& [mode, name] : movementPredictionOptions) {
        const auto selected = [&] {
            return policy.guidancePredictionModes
                   && std::ranges::find(*policy.guidancePredictionModes, mode)
                          != policy.guidancePredictionModes->end();
        };
        bool checked = selected();
        if (ImGui::Checkbox(name.data(), &checked)) {
            if (checked) {
                if (!policy.guidancePredictionModes)
                    policy.guidancePredictionModes.emplace();
                policy.guidancePredictionModes->push_back(mode);
            } else {
                std::erase(*policy.guidancePredictionModes, mode);
                if (policy.guidancePredictionModes->empty())
                    policy.guidancePredictionModes.reset();
            }
            changed = true;
        }
    }
    if (policy.guidancePredictionModes) {
        auto& modes = *policy.guidancePredictionModes;
        for (std::size_t index = 0; index < modes.size(); ++index) {
            ImGui::PushID(static_cast<int>(index));
            ImGui::Text("%zu. %s", index + 1, movementPredictionName(modes[index]).data());
            if (index > 0) {
                ImGui::SameLine();
                if (ImGui::SmallButton("Monter")) {
                    std::swap(modes[index], modes[index - 1]);
                    changed = true;
                }
            }
            ImGui::PopID();
        }
    }
    return changed;
}
} // namespace
void drawArrivalPlacementControls(Application& app) {
    if (!ImGui::CollapsingHeader("Places d'arrivee reactives"))
        return;
    auto& policy = app.document.arrivalPlacement;
    bool changed = ImGui::Checkbox("Repartir avant les trajets", &policy.enabled);
    if (changed && !policy.enabled) {
        policy.allowRestedRetarget = false;
        policy.allowStationaryGuidance = false;
        policy.guidancePredictionModes.reset();
    }
    if (policy.enabled) {
        changed |=
            ImGui::Checkbox("Autoriser la fin de cohorte au repos", &policy.allowRestedRetarget);
        ImGui::TextWrapped(
            "Autorise le freinage du groupe puis le remplacement des places generees "
            "dans les regions demandees, a precision inchangee. Aucun programme "
            "obligatoire ni voisin gare n'est deplace.");
        changed |= ImGui::Checkbox("Autoriser un detour apres blocage natif",
                                   &policy.allowStationaryGuidance);
        if (policy.allowStationaryGuidance)
            changed |= drawPredictionGrants(policy);
        else
            policy.guidancePredictionModes.reset();
        const char* visibility = "Inconnu";
        for (const auto& [value, name] : stationaryVisibilityNames)
            if (value == policy.guidanceVisibilityPolicy)
                visibility = name.data();
        if (ImGui::BeginCombo("Visibilite de guidance", visibility)) {
            for (const auto& [value, name] : stationaryVisibilityNames)
                if (ImGui::Selectable(name.data(), value == policy.guidanceVisibilityPolicy)) {
                    policy.guidanceVisibilityPolicy = value;
                    changed = true;
                }
            ImGui::EndCombo();
        }
        ImGui::TextWrapped("Visibilite differee : CPU LPA/D* seulement. Moins de controles "
                           "geometriques peut demander davantage d'expansions de recherche.");
        ImGui::TextWrapped(
            "Une tentative au repos contre les corps gares. Buts, precision et "
            "alertes de blocage conserves. Graphe de guidance grossier requis ; "
            "son routage peut etre choisi separement de la capture fine des trajets. "
            "Les requetes cinematiques, couts ponderes et directions d'arrivee "
            "imposees ne sont pas pris en charge.");
        bool independentRouting = policy.guidanceRouting.has_value();
        if (ImGui::Checkbox("Choisir le routage de guidance separement", &independentRouting)) {
            if (independentRouting)
                policy.guidanceRouting.emplace();
            else
                policy.guidanceRouting.reset();
            changed = true;
        }
        if (policy.guidanceRouting) {
            changed |= drawIncrementalGraphControls(*policy.guidanceRouting);
            if (policy.guidanceRouting->useFineGraph)
                ImGui::TextUnformatted("Capture fine non prise en charge pour la guidance");
        } else
            ImGui::TextWrapped("Routage de chaque acteur conserve ; une capture fine heritee "
                               "reste refusee par la guidance.");
        const auto current = [&] {
            for (const auto& [value, name] : arrivalPlacementNames)
                if (value == policy.algorithm)
                    return name.data();
            return "Inconnu";
        }();
        if (ImGui::BeginCombo("Geometrie", current)) {
            for (const auto& [value, name] : arrivalPlacementNames)
                if (ImGui::Selectable(std::string(name).c_str(), value == policy.algorithm)) {
                    policy.algorithm = value;
                    changed = true;
                }
            ImGui::EndCombo();
        }
        constexpr auto sizeType =
            sizeof(std::size_t) == sizeof(std::uint64_t) ? ImGuiDataType_U64 : ImGuiDataType_U32;
        changed |= ImGui::InputScalar(
            "Checks geometriques par plan de detour", sizeType, &policy.guidancePairChecks);
        ImGui::TextWrapped("Quota cumulatif de preparation : proposition et ajustement. "
                           "Ensuite, chaque chord inspecte au plus les corps retenus, bornes "
                           "par le plafond d'acteurs. Quotas des intentions physiques distincts.");
        changed |= ImGui::InputScalar("Orientation choisie", sizeType, &policy.option);
        changed |= ImGui::InputScalar("Periode des orientations", sizeType, &policy.maximumOptions);
        changed |= ImGui::InputFloat("Marge des places (m)", &policy.margin);
        changed |= ImGui::InputScalar("Acteurs inspectes max", sizeType, &policy.maximumAgents);
        changed |= ImGui::InputScalar(
            "Preparation max (octets)", sizeType, &policy.maximumPreparationBytes);
        ImGui::TextWrapped(
            "Ground continu, trajet simple cinematique. Buts et rayons demandes conserves."
            " Precision des places : tolerance des waypoints. Les reservations peuvent etre "
            "activees separement avant le depart. Fin de cohorte et detour apres blocage "
            "restent incompatibles avec les reservations. Modeles pilotes et programmes "
            "repetes sont refuses.");
        if (!policy.valid())
            ImGui::TextUnformatted("Configuration invalide");
    }
    if (app.runner.current(app.document)) {
        const auto& result = app.runner.arrivalPlacement;
        ImGui::Text("Applique : %s | routes : %zu | preparation : %zu octets",
                    result.applied ? "oui" : "non",
                    result.preparedRoutes,
                    result.preparationBytes);
        if (policy.allowRestedRetarget) {
            const auto& recovery = app.runner.restedRetarget;
            ImGui::TextUnformatted(resultName(recovery.status));
            ImGui::Text("Fin de cohorte : %s | publications %zu | places %zu | pic %zu octets",
                        phaseName(recovery.phase),
                        recovery.publications,
                        recovery.endpoints,
                        recovery.peakPreparationBytes);
        }
    }
    if (app.runner.current(app.document) && policy.allowStationaryGuidance) {
        const auto& guidance = app.runner.stationaryGuidance;
        ImGui::TextUnformatted(resultName(guidance.status));
        ImGui::Text("Detour : %s | tentatives %zu | plans %zu | observe %zu octets",
                    phaseName(guidance.phase),
                    guidance.attempts,
                    guidance.endpoints,
                    guidance.peakPreparationBytes);
        if (guidance.lastPreparation) {
            ImGui::Text("Preparation : %s | essais %zu | pas %zu (+ freinage %zu)",
                        preparationName(guidance.lastPreparation->status),
                        guidance.preparationModeAttempts,
                        guidance.preparationForecastSteps,
                        guidance.brakingForecastSteps);
            if (guidance.lastPreparation->selected)
                ImGui::Text("Dernier choix : %s",
                            movementPredictionName(*guidance.lastPreparation->selected).data());
        }
    }
    if (changed)
        app.changed();
}
} // namespace rgn_editor
