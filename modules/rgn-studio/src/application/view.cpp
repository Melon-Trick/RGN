// Adapted UI composition from the former RGN Studio; see licenses/LEGACY_MIT_LICENSE.
#include "view.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <rgn/version.h>

namespace rgn::studio {
ViewCommand Workspace::draw(const Frame& frame) {
    ViewCommand command = ViewCommand::none;
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("Fichier")) {
            if (ImGui::MenuItem("Quitter")) command = ViewCommand::close;
            ImGui::EndMenu();
        }
        ImGui::Text("RGN | Navigation Studio");
        ImGui::EndMainMenuBar();
    }
    const auto dock = ImGui::DockSpaceOverViewport();
    if (!layoutInitialized_) {
        // Reuse the former Studio's split/dock composition, with state owned by
        // this workspace and the split chosen through public settings.
        auto center = dock;
        const auto inspector = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, inspectorShare_, nullptr, &center);
        ImGui::DockBuilderDockWindow("Espace de travail", center);
        ImGui::DockBuilderDockWindow("Inspection", inspector);
        ImGui::DockBuilderFinish(dock);
        layoutInitialized_ = true;
    }
    ImGui::Begin("Espace de travail");
    ImGui::TextUnformatted("RGN - nouveau noyau");
    ImGui::Separator();
    ImGui::TextUnformatted("Aucune scene chargee.");
    ImGui::TextWrapped("Les donnees et les parcours de navigation seront affiches ici lorsqu'ils seront disponibles.");
    ImGui::End();
    ImGui::Begin("Inspection");
    ImGui::Text("Noyau %s", rgn::version::text);
    ImGui::TextWrapped("Navigation : indisponible dans cette version");
    ImGui::Separator();
    ImGui::Text("Surface : %d x %d", frame.width, frame.height);
    ImGui::Text("Image : %llu", static_cast<unsigned long long>(frame.index));
    // Unit conversion, not a configurable simulation time step.
    constexpr double millisecondsPerSecond = 1000;
    ImGui::Text("Derniere image : %.3f ms", frame.elapsedSeconds * millisecondsPerSecond);
    ImGui::End();
    return command;
}
} // namespace rgn::studio
