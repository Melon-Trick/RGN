#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <array>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <imgui.h>
#include <iostream>
#include <vector>

#include <rgn_editor/application.h>
#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/panels/cohort_controls.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>

#include "assertions.h"

namespace {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
Document fixture(const char* source, AvoidanceIntentMode mode) {
    auto d = loadDocument(source);
    d.ground.maximumInspectionCells = 0;
    d.inspection.capacity(2048);
    d.actors.assign(2, ActorDefinition{});
    d.actors[0].start = {-4, 0, 0};
    d.actors[0].goal = {4, 0, 0};
    d.actors[1].start = {0, -4, 0};
    d.actors[1].goal = {0, 4, 0};
    for (auto& actor : d.actors) {
        actor.profile.radius = .15F;
        actor.profile.height = .3F;
        actor.controller.arrivalRadius(.2F);
    }
    d.avoidanceIntents.mode = mode;
    d.arrivalPlacement.guidanceRouting = NavigationIncrementalSettings{}.fineGraph(false);
    auto& policy = d.stationaryCohort;
    policy.execution = {true, 1U << 22, 0};
    policy.grant = {16, 4, 100000};
    policy.grant.trackingMargin = .025F;
    policy.grant.forecast.step(Runner::timeStep).steps(8192).hold(1);
    policy.modes =
        std::vector{MovementPredictionMode::tracking, MovementPredictionMode::brakingPrefix};
    return d;
}
struct Panel {
    Application& app;
    ImVec2 button;
    bool located{};
    void frame(ImVec2 mouse, bool down) {
        auto& io = ImGui::GetIO();
        io.AddMousePosEvent(mouse.x, mouse.y);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({880, 1150});
        ImGui::Begin("Cohort controls contract", nullptr, ImGuiWindowFlags_NoTitleBar);
        ImGui::SetNextItemOpen(true, ImGuiCond_Always);
        drawStationaryCohortControls(app);
        if (!located) {
            const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            button = {(a.x + b.x) * .5F, (a.y + b.y) * .5F};
            located = true;
        }
        ImGui::End();
        ImGui::EndFrame();
    }
    void click() {
        frame({-100, -100}, false);
        frame(button, false);
        frame(button, true);
        frame(button, false);
    }
};
void disabledInputs(const char* source, AvoidanceIntentMode mode) {
    for (unsigned scenario = 0; scenario < 6; ++scenario) {
        Application app;
        app.document = fixture(source, mode);
        require(app.runner.rebuild(app.document), "UI fixture rebuild");
        if (scenario == 0)
            app.document.stationaryCohort.execution.enabled = false;
        if (scenario == 1)
            app.document.stationaryCohort.execution.maximumWorkspaceBytes = 0;
        if (scenario == 2)
            app.document.stationaryCohort.modes.reset();
        if (scenario == 3)
            app.playing = true;
        if (scenario == 4)
            ++app.document.revision;
        if (scenario == 5)
            app.rebuild();
        const std::array before{app.runner.actors()[0].physicalMovementObservation(),
                                app.runner.actors()[1].physicalMovementObservation()};
        Panel panel{app};
        panel.click();
        require(
            !app.runner.stationaryCohort.requestedGrant
                && !app.runner.reservedExecutionAudit().retained && app.runner.seconds == 0
                && motion_detail::identicalMovementState(
                    app.runner.actors()[0].physicalMovementObservation(), before[0])
                && motion_detail::identicalMovementState(
                    app.runner.actors()[1].physicalMovementObservation(), before[1]),
            "disabled, incomplete, playing, stale or worker-owned UI cannot invoke preparation");
    }
}
void movementRefusal(const char* source, AvoidanceIntentMode mode) {
    Application app;
    app.document = fixture(source, mode);
    require(app.runner.rebuild(app.document) && app.runner.step(app.document), "moving UI fixture");
    const auto before = app.runner.actors()[0].physicalMovementObservation();
    require(before.velocity != Vec3{} || before.acceleration != Vec3{}, "fixture must be moving");
    Panel panel{app};
    panel.click();
    require(app.runner.stationaryCohort.requestedGrant
                && app.runner.stationaryCohort.status == MovementPreparationStatus::unsupportedPlan
                && !app.runner.stationaryCohort.published && !app.error.empty()
                && motion_detail::identicalMovementState(
                    app.runner.actors()[0].physicalMovementObservation(), before),
            "explicit click on moving group refuses without braking or moving it");
}
void execute(const char* source, AvoidanceIntentMode mode, const std::filesystem::path& output) {
    Application app;
    app.document = fixture(source, mode);
    require(app.runner.rebuild(app.document), "ready UI rebuild");
    Panel panel{app};
    panel.click();
    require(app.runner.stationaryCohort.published && app.runner.seconds == 0,
            "one real ImGui click invokes the persisted grant without a physical step");
    panel.click();
    require(app.runner.stationaryCohort.published && app.runner.seconds == 0,
            "installed execution disables repeat clicks and preserves its receipt");
    for (std::size_t frame = 0;
         frame < 4096 && (!app.runner.actors()[0].arrived || !app.runner.actors()[1].arrived);
         ++frame)
        require(app.runner.step(app.document), "UI prepared physical continuation");
    require(app.runner.actors()[0].arrived && app.runner.actors()[1].arrived,
            "UI cohort finishes both routes");
    saveRunReport(app.document, app.runner, output);
}
} // namespace
int main(int argc, char** argv) try {
    require(argc == 2, "fixture path");
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {900, 1200};
    io.DeltaTime = 1.F / 60;
    io.BackendFlags = ImGuiBackendFlags_RendererHasTextures;
    io.Fonts->AddFontDefault();
    const auto output = std::filesystem::current_path() / "cohort-controls-tests";
    std::filesystem::create_directories(output);
    for (const auto mode :
         {AvoidanceIntentMode::reactiveOnly, AvoidanceIntentMode::certifiedRecovery}) {
        disabledInputs(argv[1], mode);
        movementRefusal(argv[1], mode);
        execute(
            argv[1],
            mode,
            output
                / (mode == AvoidanceIntentMode::reactiveOnly ? "reactive.json" : "certified.json"));
    }
    ImGui::DestroyContext();
    std::cout
        << "cohort_ui_disabled=12 moving_refusals=2 real_clicks=2 repeat_refusals=2 arrivals=4\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
