#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>

#include <imgui.h>

#include <rgn_editor/panels/reservation_cbs_controls.h>
namespace rgn_editor {
bool drawReservationCbsSearchControls(rgn::NavigationReservationCbsSettings& settings) {
    const auto* current = rgn::reservationCbsSearchCapabilities(settings.searchAlgorithm);
    bool changed{};
    if (ImGui::BeginCombo("Recherche CBS", current ? current->label : "Inconnue")) {
        for (const auto& option : rgn::reservationCbsSearchAlgorithms)
            if (ImGui::Selectable(option.label, settings.searchAlgorithm == option.algorithm)) {
                settings.search(option.algorithm);
                if (option.exact)
                    settings.factor(1.);
                changed = true;
            }
        ImGui::EndCombo();
    }
    current = rgn::reservationCbsSearchCapabilities(settings.searchAlgorithm);
    ImGui::BeginDisabled(current && current->exact);
    changed |= ImGui::InputDouble(
        "Facteur objectif CBS", &settings.maximumObjectiveFactor, .05, .25, "%.3f");
    ImGui::EndDisabled();
    ImGui::TextDisabled("Borne sur la somme des arrivees du catalogue prepare");
    if (!settings.valid())
        ImGui::TextUnformatted("Configuration CBS invalide");
    return changed;
}
} // namespace rgn_editor
