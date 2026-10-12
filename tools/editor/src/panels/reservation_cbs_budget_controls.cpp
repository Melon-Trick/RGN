#include <rgn/motion/control/navigation_reservation_cbs_settings.h>

#include <cstdint>
#include <imgui.h>
#include <limits>

#include <rgn_editor/panels/reservation_cbs_controls.h>
namespace rgn_editor {
bool drawReservationCbsBudgetControls(rgn::NavigationReservationCbsSettings& settings) {
    const auto* current = rgn::reservationCbsBudgetCapabilities(settings.budgetMode);
    bool changed{};
    if (ImGui::BeginCombo("Budget CBS", current ? current->label : "Inconnu")) {
        for (const auto& option : rgn::reservationCbsBudgetModes)
            if (ImGui::Selectable(option.label, settings.budgetMode == option.mode)) {
                settings.budget(option.mode);
                changed = true;
            }
        ImGui::EndCombo();
    }
    current = rgn::reservationCbsBudgetCapabilities(settings.budgetMode);
    const bool fixed = current && current->fixedCounts;
    ImGui::BeginDisabled(fixed);
    changed |= ImGui::InputDouble("Duree de recherche CBS max (s)", &settings.maximumSeconds);
    ImGui::EndDisabled();
    ImGui::BeginDisabled(!fixed);
    const struct {
        const char* label;
        std::size_t* value;
    } counts[]{{"Noeuds CBS max", &settings.maximumNodes},
               {"Comparaisons CBS max", &settings.maximumExpansions}};
    for (const auto& count : counts) {
        auto value = static_cast<std::uint64_t>(*count.value);
        if (ImGui::InputScalar(count.label, ImGuiDataType_U64, &value)
            && value <= std::numeric_limits<std::size_t>::max()) {
            *count.value = static_cast<std::size_t>(value);
            changed = true;
        }
    }
    ImGui::EndDisabled();
    ImGui::TextDisabled(
        "Duree apres preparation des routes ; memoire et annulation toujours limitees");
    if (!settings.valid())
        ImGui::TextUnformatted("Configuration CBS invalide");
    return changed;
}
} // namespace rgn_editor
