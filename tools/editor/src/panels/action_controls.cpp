#include <cstddef>
#include <cstdint>
#include <imgui.h>
#include <utility>

#include <rgn_editor/actors/actions/settings.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/panels/action_controls.h>

namespace rgn_editor {
namespace {
bool editCount(const char* label, std::size_t& value) {
    auto candidate = static_cast<std::uint64_t>(value);
    if (!ImGui::InputScalar(label, ImGuiDataType_U64, &candidate))
        return false;
    if (!std::in_range<std::size_t>(candidate)) {
        ImGui::SetTooltip("Plafond hors capacite de l'ABI");
        return false;
    }
    value = static_cast<std::size_t>(candidate);
    return true;
}
} // namespace
bool drawActorActionControls(ActorDefinition& actor) {
    if (!ImGui::TreeNode("Execution des actions"))
        return false;
    auto& value = actor.actionSettings;
    bool changed = ImGui::InputFloat("Delai max. (s)", &value.timeoutSeconds);
    changed |= ImGui::InputFloat("Gravite de l'arc (m/s2)", &value.gravityAcceleration);
    changed |= ImGui::InputFloat("Pas de verification (s)", &value.sampleSeconds, 0, 0, "%.6g");
    changed |= editCount("Points max. par action", value.maximumActionPoints);
    changed |= editCount("Points max. du plan", value.maximumPlanPoints);
    changed |= ImGui::InputFloat("Degagement du bord (m)", &value.upperEdgeClearance);
    // The same public waypoint tolerance is consumed by the native controller
    // and the host approach check. There is no second hidden action tolerance.
    changed |=
        ImGui::InputFloat("Tolerance des waypoints (m)", &actor.controller.waypointTolerance);
    changed |=
        ImGui::InputFloat("Projection max. des acces (cellules)", &value.accessProjectionCells);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Distance = choix x max(taille, hauteur cellule). Zero : point exact.\n"
                          "Le corps et les obstacles restent verifies separement.");
    if (!value.valid() || !actor.controller.valid())
        ImGui::TextUnformatted("Configuration d'action invalide");
    ImGui::TreePop();
    return changed;
}
} // namespace rgn_editor
