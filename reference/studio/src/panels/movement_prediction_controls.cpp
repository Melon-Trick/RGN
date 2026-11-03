#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>

#include <algorithm>
#include <cstddef>
#include <imgui.h>
#include <optional>
#include <utility>
#include <vector>

#include <rgn_editor/panels/movement_prediction_controls.h>
#include <rgn_editor/panels/movement_prediction_options.h>

namespace rgn_editor {
const char* movementPreparationStatusName(rgn::MovementPreparationStatus status) noexcept {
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

bool drawMovementPredictionGrants(std::optional<std::vector<rgn::MovementPredictionMode>>& modes) {
    bool changed{};
    for (const auto& [mode, name] : movementPredictionOptions) {
        bool checked = modes && std::ranges::find(*modes, mode) != modes->end();
        if (ImGui::Checkbox(name, &checked)) {
            if (checked) {
                if (!modes)
                    modes.emplace();
                modes->push_back(mode);
            } else {
                std::erase(*modes, mode);
                if (modes->empty())
                    modes.reset();
            }
            changed = true;
        }
    }
    if (!modes)
        return changed;
    for (std::size_t index = 0; index < modes->size(); ++index) {
        ImGui::PushID(static_cast<int>(index));
        ImGui::Text("%zu. %s", index + 1, movementPredictionName((*modes)[index]));
        if (index > 0) {
            ImGui::SameLine();
            if (ImGui::SmallButton("Monter")) {
                std::swap((*modes)[index], (*modes)[index - 1]);
                changed = true;
            }
        }
        ImGui::PopID();
    }
    return changed;
}
} // namespace rgn_editor
