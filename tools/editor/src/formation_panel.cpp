#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <imgui.h>

#include <bts_editor/application.h>

#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "bts_editor/formation_program.h"

namespace bts_editor {
void drawFormationControls(Application& app) {
    if (!ImGui::TreeNode("Formation du groupe"))
        return;
    auto& program = app.document.formation;
    auto& settings = program.settings;
    bool changed = ImGui::Checkbox("Rejoindre les places", &program.enabled);
    if (changed && program.enabled) {
        app.document.reservationsEnabled = true;
        app.document.reservationRecovery.delay().orders(8);
    }
    int shape = static_cast<int>(settings.shape);
    if (ImGui::Combo("Disposition",
                     &shape,
                     formationNames.data(),
                     static_cast<int>(formationNames.size()))) {
        settings.shape = static_cast<beyond_the_stars::NavigationFormationShape>(shape);
        changed = true;
    }
    changed |= ImGui::DragFloat3("Origine", &program.frame.translation.x, .1F);
    float heading = std::atan2(program.frame.forward.y, program.frame.forward.x);
    if (ImGui::SliderAngle("Rotation", &heading, -180, 180)) {
        program.frame.forward = {std::cos(heading), std::sin(heading), 0};
        program.frame.up = {0, 0, 1};
        changed = true;
    }
    changed |= ImGui::DragFloat("Espacement (m)", &settings.spacing, .1F, .01F, 100);
    changed |=
        ImGui::DragFloat("Largeur disponible (0 = libre)", &settings.corridorWidth, .1F, 0, 100);
    changed |= ImGui::DragFloat("Marge entre places (m)", &settings.clearanceMargin, .05F, 0, 10);
    changed |= ImGui::InputDouble("Cout de changement (s)", &settings.switchPenalty, .1, 1, "%.2f");
    std::uint64_t columns = settings.columns, agents = settings.maximumAgents,
                  slots = settings.maximumSlots, evaluations = settings.maximumEvaluations,
                  assignments = settings.maximumAssignments;
    changed |= ImGui::InputScalar("Colonnes", ImGuiDataType_U64, &columns);
    changed |= ImGui::InputScalar("Plafond agents", ImGuiDataType_U64, &agents);
    changed |= ImGui::InputScalar("Plafond places", ImGuiDataType_U64, &slots);
    changed |= ImGui::InputScalar("Plafond evaluations", ImGuiDataType_U64, &evaluations);
    changed |= ImGui::InputScalar("Affectations candidates", ImGuiDataType_U64, &assignments);
    settings.columns = static_cast<std::size_t>(std::max<std::uint64_t>(1, columns));
    settings.maximumAgents = static_cast<std::size_t>(std::max<std::uint64_t>(1, agents));
    settings.maximumSlots = static_cast<std::size_t>(std::max<std::uint64_t>(1, slots));
    settings.maximumEvaluations = static_cast<std::size_t>(std::max<std::uint64_t>(1, evaluations));
    settings.maximumAssignments = static_cast<std::size_t>(std::max<std::uint64_t>(1, assignments));
    if (settings.shape == beyond_the_stars::NavigationFormationShape::custom) {
        if (ImGui::Button("Ajouter une place") && program.slots.size() < settings.maximumSlots) {
            std::uint64_t id = 1;
            while (std::ranges::any_of(program.slots,
                                       [id](const auto& slot) { return slot.id == id; }))
                ++id;
            program.slots.push_back({id, program.frame.translation, 1.5F});
            changed = true;
        }
        for (std::size_t i = 0; i < program.slots.size();) {
            ImGui::PushID(static_cast<int>(i));
            auto& slot = program.slots[i];
            changed |= ImGui::DragFloat3("Place", &slot.position.x, .1F);
            changed |= ImGui::DragFloat("Rayon disponible", &slot.clearance, .05F, 0, 100);
            const bool remove = ImGui::Button("Retirer");
            ImGui::PopID();
            if (remove) {
                program.slots.erase(program.slots.begin() + static_cast<std::ptrdiff_t>(i));
                changed = true;
            } else
                ++i;
        }
    }
    if (app.runner.current(app.document) && program.enabled) {
        const auto& result = app.runner.formationResult;
        ImGui::Text("%zu places | %.2f ms | %zu evaluations",
                    result.assignments.size(),
                    app.runner.formationMs,
                    result.evaluations);
    }
    if (changed)
        app.changed();
    ImGui::TreePop();
}
} // namespace bts_editor
