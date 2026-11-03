#include <rgn/navigation/foundation/navigation_domain.h>

#include <imgui.h>
#include <utility>

#include <rgn_editor/application.h>
#include <rgn_editor/panels/action_controls.h>
#include <rgn_editor/scene/document.h>

namespace rgn_editor {
void drawAgentCapabilities(Application& app, ActorDefinition& actor) {
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .52F);
    using namespace rgn;
    bool flight = actor.profile.supports(navigation_domains::volume);
    ImGui::BeginDisabled(actor.profile.domains.allowsAll());
    if (ImGui::Checkbox("Autoriser le vol", &flight)) {
        if (flight)
            static_cast<void>(actor.profile.domains.allow(navigation_domains::volume));
        else {
            // The editor exposes built-in domains. Explicit custom permissions are preserved.
            NavigationDomainSet domains;
            for (const auto domain : actor.profile.domains.values())
                if (domain != navigation_domains::volume)
                    static_cast<void>(domains.allow(domain));
            actor.profile.domains = std::move(domains);
            actor.navigationDomain = navigation_domains::ground;
        }
        app.changed();
    }
    ImGui::EndDisabled();
    int locomotion = actor.navigationDomain == navigation_domains::volume ? 1 : 0;
    if (ImGui::BeginCombo("Deplacement", locomotion == 0 ? "Au sol" : "Vol 3D")) {
        for (int choice = 0; choice < 2; ++choice) {
            ImGui::BeginDisabled(choice == 1 && !flight);
            if (ImGui::Selectable(choice == 0 ? "Au sol" : "Vol 3D", locomotion == choice)) {
                actor.navigationDomain =
                    choice == 0 ? navigation_domains::ground : navigation_domains::volume;
                app.changed();
            }
            ImGui::EndDisabled();
        }
        ImGui::EndCombo();
    }
    auto edited = actor.capabilities;
    if (!edited.customLimits) {
        const auto& world = app.document.ground;
        edited.slopeDegrees = world.maximumWalkableSlopeDegrees;
        edited.stepHeight = world.maximumClimb;
        edited.jumpRise = world.maximumJumpRise;
        edited.jumpDistance = world.maximumJumpDistance;
        edited.fallDistance = world.maximumFallDistance;
    }
    bool changed = false;
    if (ImGui::TreeNodeEx("Marche", ImGuiTreeNodeFlags_DefaultOpen)) {
        changed |= ImGui::Checkbox("Autoriser##walk", &edited.walk);
        ImGui::BeginDisabled(!edited.walk);
        changed |= ImGui::DragFloat("Pente max.",
                                    &edited.slopeDegrees,
                                    .5F,
                                    0,
                                    89,
                                    "%.1f deg",
                                    ImGuiSliderFlags_AlwaysClamp);
        changed |= ImGui::DragFloat(
            "Marche max.", &edited.stepHeight, .01F, 0, 3, "%.2f m", ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndDisabled();
        ImGui::TreePop();
    }
    if (ImGui::TreeNodeEx("Saut", ImGuiTreeNodeFlags_DefaultOpen)) {
        changed |= ImGui::Checkbox("Autoriser##jump", &edited.jump);
        ImGui::BeginDisabled(!edited.jump);
        changed |= ImGui::DragFloat("Hauteur du saut",
                                    &edited.jumpRise,
                                    .05F,
                                    0,
                                    10,
                                    "%.2f m",
                                    ImGuiSliderFlags_AlwaysClamp);
        changed |= ImGui::DragFloat("Portee max.",
                                    &edited.jumpDistance,
                                    .05F,
                                    0,
                                    20,
                                    "%.2f m",
                                    ImGuiSliderFlags_AlwaysClamp);
        changed |= ImGui::DragFloat("Vitesse XY",
                                    &edited.jumpSpeed,
                                    .05F,
                                    .1F,
                                    20,
                                    "%.2f m/s",
                                    ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndDisabled();
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Chute")) {
        changed |= ImGui::Checkbox("Autoriser##drop", &edited.drop);
        ImGui::BeginDisabled(!edited.drop);
        changed |= ImGui::DragFloat("Hauteur max.##drop",
                                    &edited.fallDistance,
                                    .05F,
                                    0,
                                    30,
                                    "%.2f m",
                                    ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndDisabled();
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Escalade")) {
        changed |= ImGui::Checkbox("Autoriser##climb", &edited.climb);
        ImGui::BeginDisabled(!edited.climb);
        changed |= ImGui::DragFloat("Hauteur max.##climb",
                                    &edited.climbHeight,
                                    .05F,
                                    0,
                                    30,
                                    "%.2f m",
                                    ImGuiSliderFlags_AlwaysClamp);
        changed |= ImGui::DragFloat("Vitesse##climb",
                                    &edited.climbSpeed,
                                    .05F,
                                    .1F,
                                    10,
                                    "%.2f m/s",
                                    ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndDisabled();
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Echelle")) {
        changed |= ImGui::Checkbox("Autoriser##ladder", &edited.ladder);
        ImGui::BeginDisabled(!edited.ladder);
        changed |= ImGui::DragFloat("Vitesse##ladder",
                                    &edited.ladderSpeed,
                                    .05F,
                                    .1F,
                                    10,
                                    "%.2f m/s",
                                    ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndDisabled();
        ImGui::TreePop();
    }
    if (changed) {
        edited.customLimits = true;
        actor.capabilities = edited;
        if ((edited.jump || edited.drop) && app.document.ground.maximumGeneratedLinks == 0)
            app.document.ground.maximumGeneratedLinks = 256;
        app.changed();
    }
    if (ImGui::TreeNode("Acceleration et freinage")) {
        bool motionChanged = ImGui::SliderFloat(
            "Acceleration", &actor.profile.maximumAcceleration, .1F, 100, "%.1f m/s2");
        motionChanged |= ImGui::SliderFloat(
            "Deceleration", &actor.profile.maximumDeceleration, .1F, 100, "%.1f m/s2");
        motionChanged |=
            ImGui::SliderFloat("Jerk", &actor.profile.maximumJerk, .1F, 500, "%.1f m/s3");
        if (motionChanged)
            app.changed();
        ImGui::TreePop();
    }
    if (drawActorActionControls(actor))
        app.changed();
    ImGui::PopItemWidth();
}
} // namespace rgn_editor
