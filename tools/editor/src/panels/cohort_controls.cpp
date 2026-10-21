#include <cstddef>
#include <cstdint>
#include <exception>
#include <imgui.h>

#include <rgn_editor/application.h>
#include <rgn_editor/panels/cohort_controls.h>
#include <rgn_editor/panels/movement_prediction_controls.h>
#include <rgn_editor/runner.h>

namespace rgn_editor {
void drawStationaryCohortControls(Application& app) {
    if (!ImGui::CollapsingHeader("Preparation collective au repos"))
        return;
    auto& policy = app.document.stationaryCohort;
    auto& grant = policy.grant;
    bool changed = ImGui::Checkbox("Autoriser cette preparation", &policy.execution.enabled);
    ImGui::TextWrapped("Une demande explicite pour le groupe complet au repos. "
                       "Les corps gares, destinations et marges sont conserves. "
                       "Aucune tentative au chargement ou au reset.");
    constexpr auto sizeType =
        sizeof(std::size_t) == sizeof(std::uint64_t) ? ImGuiDataType_U64 : ImGuiDataType_U32;
    const struct {
        const char* label;
        std::size_t* value;
    } limits[]{
        {"Corps max (mobiles et fixes)", &grant.maximumBodies},
        {"Ordres autorises max", &grant.maximumOrders},
        {"Controles de certificat max", &grant.maximumCertificateChecks},
        {"Pas physiques de preparation max", &grant.forecast.maximumSteps},
        {"Memoire preparation et execution (octets)", &policy.execution.maximumWorkspaceBytes},
    };
    for (const auto& limit : limits)
        changed |= ImGui::InputScalar(limit.label, sizeType, limit.value);
    changed |= ImGui::InputFloat("Marge de suivi collective (m)", &grant.trackingMargin);
    changed |= ImGui::InputFloat("Pas de prevision collective (s)", &grant.forecast.timeStep);
    changed |= ImGui::InputDouble("Occupation terminale de preparation (s)",
                                  &grant.forecast.goalHoldSeconds);
    changed |= ImGui::InputDouble("Delai total preparation et execution (s, 0 : sans echeance)",
                                  &policy.execution.maximumSeconds);
    ImGui::Text("Pas physique du Studio : %.9g s", Runner::timeStep);
    ImGui::TextWrapped("Choisir tous les plafonds et au moins un comportement. "
                       "Zero corps, ordres, controles ou octets signifie non accorde. "
                       "Le pas doit correspondre au pas physique du Studio.");
    ImGui::PushID("cohort-modes");
    changed |= drawMovementPredictionGrants(policy.modes);
    ImGui::PopID();
    if (changed)
        app.changed();
    const auto active = app.runner.reservedExecutionAudit().retained;
    const bool available = policy.ready() && !changed && !app.playing && !app.job.active()
                           && app.runner.current(app.document) && !app.runner.intentBusy()
                           && !app.runner.trafficBusy() && !active;
    ImGui::BeginDisabled(!available);
    if (ImGui::Button("Preparer et publier une fois")) {
        try {
            const auto result = app.runner.prepareConfiguredStationaryCohort(app.document);
            if (!result.published)
                app.error = "Preparation collective refusee ; consulter le rapport";
        } catch (const std::exception& error) {
            app.error = error.what();
        }
    }
    ImGui::EndDisabled();
    const auto& receipt = app.runner.stationaryCohort;
    if (receipt.requestedGrant)
        ImGui::Text("Preparation : %s | publication %s | pas %zu | controles %zu",
                    movementPreparationStatusName(receipt.status),
                    receipt.published ? "oui" : "non",
                    receipt.preparation.physicalSteps,
                    receipt.preparation.certificateChecks);
}
} // namespace rgn_editor
