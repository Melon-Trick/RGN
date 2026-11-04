// Adapted UI composition from the former RGN Studio; see licenses/LEGACY_MIT_LICENSE.
#include "view.h"
#include "scene/preview.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <rgn/version.h>
#include <stdexcept>

namespace rgn::studio {
void Workspace::initializeGraphics(){renderer_=createViewportRenderer(settings_.viewport);}
void Workspace::releaseGraphics()noexcept{renderer_.reset();}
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
        const auto inspector = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, settings_.inspectorShare, nullptr, &center);
        ImGui::DockBuilderDockWindow("Espace de travail", center);
        ImGui::DockBuilderDockWindow("Inspection", inspector);
        ImGui::DockBuilderFinish(dock);
        layoutInitialized_ = true;
    }
    ImGui::Begin("Espace de travail");
    ImGui::TextUnformatted("Ground | geometrie physique et topologie");
    ImGui::Checkbox("Contours Ground",&showGround_);ImGui::SameLine();
    if(ImGui::Button("Cadrer"))framed_=false;
    const auto report=journey_.report();
    ImGui::BeginDisabled(settings_.scenario!=Scenario::none||report.pending);
    if(ImGui::Button("Planifier"))journey_.request(JourneyAction::planForward);ImGui::SameLine();
    if(ImGui::Button("Retour"))journey_.request(JourneyAction::planReverse);ImGui::SameLine();
    if(ImGui::Button(report.playing?"Pause":"Executer"))journey_.request(report.playing?JourneyAction::pause:JourneyAction::play);ImGui::SameLine();
    if(ImGui::Button("Pas"))journey_.request(JourneyAction::step);ImGui::SameLine();
    if(ImGui::Button("Interrompre"))journey_.request(JourneyAction::interrupt);
    ImGui::EndDisabled();
    const auto available=ImGui::GetContentRegionAvail();
    if(available.x>=1&&available.y>=1){
        const auto size=admitViewport(static_cast<int>(available.x),static_cast<int>(available.y),settings_.viewport);
        if(!size)throw std::length_error("Viewport attachment budget/dimension exceeded");
        const auto aspect=static_cast<double>(size->width)/size->height;
        if(!framed_){if(!camera_.frame(scene_.bounds(),aspect))throw std::runtime_error("Scene outside configured camera frustum");framed_=true;}
        const auto matrices=camera_.matrices(aspect);if(!matrices)throw std::runtime_error("Invalid camera matrices");
        const auto image=renderer_->render(scene_,journey_.view(),*matrices,*size,showGround_);
        const auto flip=renderer_->flipVertical();
        ImGui::Image(image,ImVec2(static_cast<float>(size->width),static_cast<float>(size->height)),
            ImVec2(0,flip?1.F:0.F),ImVec2(1,flip?0.F:1.F));
    }
    ImGui::End();
    ImGui::Begin("Inspection");
    ImGui::Text("Noyau %s", rgn::version::text);
    const auto observed=journey_.view().observation;
    ImGui::TextWrapped("Corps vert : observation physique. Lignes colorees : prediction preparee.");
    ImGui::TextUnformatted(journeyPhaseName(report.phase));
    ImGui::Text("Temps physique : %.3f s",observed.time);
    ImGui::TextWrapped("Position : %.3f %.3f %.3f",observed.state.position.x,observed.state.position.y,observed.state.position.z);
    ImGui::Text("Vitesse : %.3f",observed.state.velocity.length());
    ImGui::Text("Controle : %s",observed.owner?"tenu":"libre");
    ImGui::Text("Action : %zu",report.action);
    ImGui::Text("Modele : %.*s",static_cast<int>(report.model.size()),report.model.data()?report.model.data():"");
    ImGui::TextWrapped("Travail nav / hote : %llu / %llu",static_cast<unsigned long long>(report.navigationWork),static_cast<unsigned long long>(report.physicalWork));
    ImGui::Text("Retard simule : %.4f s",report.backlog);
    if(!report.problem.empty())ImGui::TextWrapped("%.*s",static_cast<int>(report.problem.size()),report.problem.data());
    if(report.execution.issue!=ExecutionIssue::none)ImGui::Text("Cause : %d / mouvement %d",static_cast<int>(report.execution.issue),static_cast<int>(report.execution.movement));
    ImGui::TextWrapped("Pause gele le monde de test. Interrompre attend un freinage ou un atterrissage.");
    ImGui::Separator();
    ImGui::TextWrapped("Bleu : topologie Ground, pas une trajectoire physique.");
    ImGui::Separator();
    double yaw=camera_.settings().yaw,pitch=camera_.settings().pitch;
    const auto cameraOpen=ImGui::TreeNode("Camera");
    if(cameraOpen){
    ImGui::TextWrapped("Radians, Y vertical");
    const auto yawChanged=ImGui::InputDouble("Azimut",&yaw);
    const auto pitchChanged=ImGui::InputDouble("Elevation",&pitch);
    if((yawChanged||pitchChanged)&&!camera_.setAngles(yaw,pitch))ImGui::TextUnformatted("Angle refuse : valeur non finie ou pole.");
    ImGui::Text("Distance : %.3f",camera_.distance());
    ImGui::Text("FOV : %.3f",settings_.camera.fieldOfView);
    ImGui::Text("Plans : %.3f / %.3f",settings_.camera.nearPlane,settings_.camera.farPlane);
    ImGui::TreePop();}
    ImGui::Separator();
    const auto& ground=scene_.ground();
    ImGui::Text("Triangles : %zu",scene_.triangles().size());
    ImGui::Text("Polygones : %zu",ground.mesh->polygons().size());
    ImGui::Text("Travail Ground : %llu",static_cast<unsigned long long>(ground.statistics.work));
    ImGui::Text("Pic scratch : %zu octets",ground.statistics.peakTemporaryBytes);
    ImGui::Text("Topologie : %zu octets",ground.statistics.retainedBytes);
    ImGui::Text("Quota cible : %zu octets",settings_.viewport.maximumTargetBytes);
    ImGui::Text("Quota sommets : %d",settings_.viewport.maximumVertices);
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
