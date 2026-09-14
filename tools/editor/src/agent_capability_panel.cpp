#include <imgui.h>

#include <bts_editor/agent_capabilities.h>
#include <bts_editor/application.h>
#include <bts_editor/document.h>

namespace bts_editor {
void drawAgentCapabilities(Application& app, ActorDefinition& actor) {
    if (!ImGui::CollapsingHeader("Capacites et droits", ImGuiTreeNodeFlags_DefaultOpen))
        return;
    auto& capabilities = actor.capabilities;
    bool changed = ImGui::Checkbox("Marcher sur le sol", &capabilities.walk);
    changed |= ImGui::Checkbox("Autoriser les sauts", &capabilities.jump);
    changed |= ImGui::Checkbox("Autoriser les chutes", &capabilities.drop);
    if (changed && (capabilities.jump || capabilities.drop)
        && app.document.ground.maximumGeneratedLinks == 0)
        app.document.ground.maximumGeneratedLinks = 256;
    if (ImGui::Checkbox("Limites propres a cet agent", &capabilities.customLimits)) {
        if (capabilities.customLimits) {
            const auto& world = app.document.ground;
            capabilities.slopeDegrees = world.maximumWalkableSlopeDegrees;
            capabilities.stepHeight = world.maximumClimb;
            capabilities.jumpRise = world.maximumJumpRise;
            capabilities.jumpDistance = world.maximumJumpDistance;
            capabilities.fallDistance = world.maximumFallDistance;
        }
        changed = true;
    }
    if (capabilities.customLimits) {
        changed |= ImGui::SliderFloat("Pente max.", &capabilities.slopeDegrees, 0, 89, "%.1f deg");
        changed |=
            ImGui::SliderFloat("Marche / ressaut max.", &capabilities.stepHeight, 0, 3, "%.2f m");
        ImGui::BeginDisabled(!capabilities.jump);
        changed |=
            ImGui::SliderFloat("Hauteur franchissable", &capabilities.jumpRise, 0, 10, "%.2f m");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(
                "Denivele entre depart et arrivee du saut. L'arc physique reste a raccorder.");
        ImGui::EndDisabled();
        ImGui::BeginDisabled(!capabilities.jump && !capabilities.drop);
        changed |=
            ImGui::SliderFloat("Portee du lien", &capabilities.jumpDistance, 0, 15, "%.2f m");
        ImGui::EndDisabled();
        ImGui::BeginDisabled(!capabilities.drop);
        changed |= ImGui::SliderFloat("Chute max.", &capabilities.fallDistance, 0, 20, "%.2f m");
        ImGui::EndDisabled();
    } else
        ImGui::TextDisabled("Pentes et marches : limites de la scene");
    ImGui::TextWrapped(
        "Saut/chute : autorisation du trajet. Execution physique encore indisponible.");
    ImGui::TextDisabled("Escalade / echelles : executeur non raccorde");
    if (!app.document.groundMode)
        ImGui::TextWrapped(
            "Ces droits concernent Ground. Le volume 3D utilise son propre domaine.");
    if (ImGui::TreeNode("Acceleration et freinage")) {
        changed |= ImGui::SliderFloat(
            "Acceleration", &actor.profile.maximumAcceleration, .1F, 100, "%.1f m/s2");
        changed |= ImGui::SliderFloat(
            "Deceleration", &actor.profile.maximumDeceleration, .1F, 100, "%.1f m/s2");
        changed |= ImGui::SliderFloat("Jerk", &actor.profile.maximumJerk, .1F, 500, "%.1f m/s3");
        ImGui::TreePop();
    }
    if (changed)
        app.changed();
}
} // namespace bts_editor
