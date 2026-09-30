#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>
#include <cmath>
#include <cstring>
#include <imgui.h>
#include <vector>

#include <bts_editor/actors/dynamics.h>
#include <bts_editor/application.h>
#include <bts_editor/scene/document.h>
#include <bts_editor/dynamics_fields.h>

namespace bts_editor {
namespace {
bool input(const char* label, float& value) {
    return ImGui::InputFloat(label, &value);
}
bool input(const char* label, bool& value) {
    return ImGui::Checkbox(label, &value);
}
bool input(const char* label, Vec3& value) {
    return ImGui::InputFloat3(label, &value.x);
}
bool input(const char* label, std::vector<float>& value) {
    if (!ImGui::TreeNode(label))
        return false;
    bool changed = false;
    for (std::size_t i = 0; i < value.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        changed |= ImGui::InputFloat("Rapport", &value[i]);
        ImGui::PopID();
    }
    if (value.size() < 64 && ImGui::Button("Ajouter un rapport")) {
        value.push_back(1);
        changed = true;
    }
    ImGui::SameLine();
    if (value.size() > 1 && ImGui::Button("Retirer le dernier")) {
        value.pop_back();
        changed = true;
    }
    ImGui::TreePop();
    return changed;
}
} // namespace
void drawActorDynamics(Application& app, ActorDefinition& actor) {
    if (!ImGui::CollapsingHeader("Modele dynamique"))
        return;
    auto& config = actor.dynamics;
    bool changed = false;
    auto kind = static_cast<int>(config.kind);
    if (ImGui::Combo("Execution",
                     &kind,
                     "Cinematique\0Vehicule\0Six degres de liberte\0Modele enregistre\0")) {
        config.kind = static_cast<DynamicsKind>(kind);
        changed = true;
    }
    if (config.kind != DynamicsKind::kinematic) {
        changed |=
            ImGui::Checkbox("Courbes d actions, reception inelastique", &config.actionMotion);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Trajectoires natives pendant les franchissements, orientation tenue "
                              "et arret a reception.");
        if (config.kind == DynamicsKind::registered) {
            std::array<char, 256> name{};
            std::strncpy(name.data(), config.modelName.c_str(), name.size() - 1);
            if (ImGui::InputText("Identifiant", name.data(), name.size())) {
                config.modelName = name.data();
                changed = true;
            }
        }
        changed |= input("Avant initial", config.forward);
        changed |= input("Haut initial", config.up);
        if (ImGui::Button("Orienter vers la destination")) {
            const auto direction = actor.goal - actor.start;
            if (direction.lengthSquared() > 1.e-8F) {
                config.forward = direction.normalized();
                const auto reference =
                    std::abs(config.forward.z) > .99F ? Vec3{0, 1, 0} : Vec3{0, 0, 1};
                config.up =
                    (reference - config.forward * beyond_the_stars::dot(reference, config.forward))
                        .normalized();
                changed = true;
            }
        }
        const auto field = [&](const char*, const char* label, auto& v) {
            changed |= input(label, v);
        };
        if (config.kind == DynamicsKind::vehicle)
            visitVehicle(config.vehicle, field);
        if (config.kind == DynamicsKind::sixDof)
            visitSixDof(config.sixDof, field);
        if (ImGui::TreeNode("Milieu")) {
            visitEnvironment(config.environment, field);
            ImGui::TreePop();
        }
        if (ImGui::TreeNode("Pilotage")) {
            changed |= ImGui::SliderFloat("Horizon (s)", &config.driver.horizon, .01F, 2.F);
            changed |= ImGui::SliderInt("Pas de prediction", &config.driver.predictionSteps, 1, 16);
            changed |= ImGui::SliderInt("Iterations", &config.driver.sweeps, 1, 4);
            changed |= ImGui::InputDouble(
                "Poids orientation", &config.driver.orientationWeight, .01, .1, "%.3f");
            changed |= ImGui::InputDouble(
                "Poids rotation", &config.driver.angularVelocityWeight, .01, .1, "%.3f");
            ImGui::TreePop();
        }
        if (!config.valid())
            ImGui::TextColored({1, .4F, .3F, 1}, "Parametres invalides");
    }
    if (changed)
        app.changed();
}
} // namespace bts_editor
