#include <cstddef>
#include <cstdint>
#include <imgui.h>

#include <rgn_editor/application.h>
#include <rgn_editor/coordination/arrival/placement.h>
namespace rgn_editor {
void drawArrivalPlacementControls(Application& app) {
    if (!ImGui::CollapsingHeader("Places d'arrivee reactives"))
        return;
    auto& policy = app.document.arrivalPlacement;
    bool changed = ImGui::Checkbox("Repartir avant les trajets", &policy.enabled);
    if (policy.enabled) {
        const auto current = [&] {
            for (const auto& [value, name] : arrivalPlacementNames)
                if (value == policy.algorithm)
                    return name.data();
            return "Inconnu";
        }();
        if (ImGui::BeginCombo("Geometrie", current)) {
            for (const auto& [value, name] : arrivalPlacementNames)
                if (ImGui::Selectable(name.data(), value == policy.algorithm)) {
                    policy.algorithm = value;
                    changed = true;
                }
            ImGui::EndCombo();
        }
        constexpr auto sizeType =
            sizeof(std::size_t) == sizeof(std::uint64_t) ? ImGuiDataType_U64 : ImGuiDataType_U32;
        changed |= ImGui::InputScalar("Orientation choisie", sizeType, &policy.option);
        changed |= ImGui::InputScalar("Periode des orientations", sizeType, &policy.maximumOptions);
        changed |= ImGui::InputFloat("Marge des places (m)", &policy.margin);
        changed |= ImGui::InputScalar("Acteurs inspectes max", sizeType, &policy.maximumAgents);
        changed |= ImGui::InputScalar(
            "Preparation max (octets)", sizeType, &policy.maximumPreparationBytes);
        ImGui::TextWrapped(
            "Ground continu, trajet simple cinematique. Buts et rayons demandes conserves."
            " Precision des places : tolerance des waypoints. Les routes reservees, modeles "
            "pilotes et programmes repetes sont refuses.");
        if (!policy.valid())
            ImGui::TextUnformatted("Configuration invalide");
    }
    if (app.runner.current(app.document)) {
        const auto& result = app.runner.arrivalPlacement;
        ImGui::Text("Applique : %s | routes : %zu | preparation : %zu octets",
                    result.applied ? "oui" : "non",
                    result.preparedRoutes,
                    result.preparationBytes);
    }
    if (changed)
        app.changed();
}
} // namespace rgn_editor
