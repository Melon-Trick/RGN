#include <rgn/navigation/foundation/navigation_domain.h>

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <imgui.h>
#include <iostream>
#include <optional>
#include <string_view>
#include <thread>
#include <utility>

#include <rgn_editor/actors/body.h>
#include <rgn_editor/application.h>
#include <rgn_editor/panels/action_controls.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/editing/scene_edit.h>
#include <rgn_editor/viewport/selection.h>

#include "assertions.h"

namespace {
using namespace rgn_editor;
using editor_tests::require;
void mouse(Application& app, float worldX, float screenX, bool down) {
    auto& io = ImGui::GetIO();
    io.AddMousePosEvent(screenX, 100);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
    ImGui::NewFrame();
    sceneViewportInput(app, {worldX, 0, 10}, {0, 0, -1}, Vec3{worldX, 0, 0});
    ImGui::EndFrame();
}
void startPose() {
    Application app;
    app.terrainWorkspace = true;
    app.document.actors.push_back({});
    app.document.procedural.terrain.amplitude = 0;
    app.document.generate();
    app.document.actors.front().start = {-4, -4, 0};
    app.document.actors.front().goal = {4, -4, 0};
    require(app.runner.rebuild(app.document), "runner build");
    for (int frame = 0; frame < 60; ++frame)
        require(app.runner.step(app.document), "runner step");
    require(app.runner.actors().front().position.x > -3.99F, "fixture did not move");
    require(app.actorPosition(0) == Vec3{-4, -4, 0},
            "terrain editor follows simulation instead of start pose");
    app.document.actors.front().start = {};
    app.changed();
    const auto goal = app.document.actors.front().goal;
    mouse(app, .2F, 100, false);
    mouse(app, .2F, 100, true);
    mouse(app, 3.2F, 140, true);
    mouse(app, 3.2F, 140, false);
    require((app.document.actors.front().start - Vec3{3, 0, 0}).length() < 1.e-5F,
            "start pose did not follow click-drag");
    require(app.document.actors.front().goal == goal && app.popup == EditTarget::none,
            "drag changes destination or opens properties");
    mouse(app, 3.2F, 150, true);
    mouse(app, 3.2F, 150, false);
    require(app.popup == EditTarget::agent, "simple click no longer opens agent properties");
}
void navigationReadOnly() {
    Application app;
    app.document.actors.push_back({});
    app.document.actors.front().start = {};
    const auto revision = app.document.revision;
    mouse(app, .2F, 100, false);
    mouse(app, .2F, 100, true);
    mouse(app, 3.2F, 140, true);
    mouse(app, 3.2F, 140, false);
    require(app.document.actors.front().start == Vec3{} && app.document.revision == revision,
            "navigation view edits agent start");
    require(app.popup == EditTarget::none && app.drag.target == EditTarget::none,
            "navigation view exposes editable properties");
}
void emptyStartup() {
    Application app;
    require(app.document.actors.empty() && app.document.objects().empty(), "startup is not empty");
    require(!app.document.triangles.empty() && app.document.geometryBounds().min.z == 0
                && app.document.geometryBounds().max.z == 0 && !app.document.undo(),
            "startup terrain is not flat or undo reveals the example");
}
void timelineSelection() {
    Application app;
    app.document.actors.push_back({});
    app.document.actors.front().start = {-4, 0, 0};
    app.document.actors.front().goal = {4, 0, 0};
    require(app.runner.rebuild(app.document), "timeline build");
    const auto initial = app.runner.actors().front().position;
    for (int step = 0; step < 120; ++step)
        require(app.runner.step(app.document), "timeline playback");
    const auto live = app.runner.actors().front().position;
    app.timelineIndex = 0;
    require(app.actorPosition(0) == initial && app.runner.actors().front().position == live,
            "seeking must show the old pose without rewinding or corrupting the simulation");
    app.terrainWorkspace = true;
    require(app.actorPosition(0) == app.document.actors.front().start,
            "history must not change the editable start pose");
    app.changed();
    require(!app.timelineFrame() && app.timelineIndex == -1,
            "world edits must invalidate the selected historical frame");
}
void selectionCommands() {
    Application app;
    app.terrainWorkspace = true;
    app.tool = EditTool::agent;
    selection::PointerInput click{{0, 0, 10}, {0, 0, -1}, Vec3{2, 3, 0}, true};
    sceneViewportInput(app, click);
    require(app.document.actors.size() == 1 && app.document.actors[0].start == Vec3{2, 3, 0}
                && app.popup == EditTarget::agent && app.tool == EditTool::select,
            "agent placement command must select its new start pose");
    auto& actor = app.document.actors[0];
    actor.navigationDomain = rgn::navigation_domains::volume;
    app.tool = EditTool::waypoint;
    app.popup = EditTarget::none;
    sceneViewportInput(app, click);
    const float height =
        bodyClearanceRadius(actor.body, actor.profile.radius, actor.profile.height, false)
        + app.document.voxelSize;
    require(actor.behavior.points.size() == 1 && actor.behavior.points[0] == Vec3{2, 3, height}
                && app.tool == EditTool::waypoint && app.popup == EditTarget::none,
            "flight placement must lift points and keep continuous waypoint admission");
    app.pointToPlace = 0;
    click.hit = Vec3{5, 6, 0};
    sceneViewportInput(app, click);
    require(actor.behavior.points.size() == 1 && actor.behavior.points[0] == Vec3{5, 6, height}
                && app.pointToPlace == -1 && app.tool == EditTool::select,
            "replacing a waypoint must not append a new one");
    actor.behavior.points.resize(256);
    app.tool = EditTool::waypoint;
    const auto revision = app.document.revision;
    sceneViewportInput(app, click);
    require(actor.behavior.points.size() == 256 && app.document.revision == revision
                && app.error == "Maximum 256 points",
            "waypoint refusal must preserve the scene");
    app.document.actors.resize(128);
    app.tool = EditTool::agent;
    sceneViewportInput(app, click);
    require(app.document.actors.size() == 128 && app.document.revision == revision
                && app.error == "Maximum 128 agents",
            "agent refusal must preserve the scene");
}
void selectionOcclusion() {
    Application app;
    app.document.actors.resize(1);
    app.document.actors[0].start = {};
    app.document.view.selectedActor = -1;
    selection::PointerInput input{{0, 0, 10}, {0, 0, -1}, Vec3{0, 0, 9}, true};
    sceneViewportInput(app, input);
    require(app.document.view.selectedActor == -1, "opaque terrain must occlude actor selection");
    app.document.view.xray = true;
    sceneViewportInput(app, input);
    require(app.document.view.selectedActor == 0 && app.popup == EditTarget::none,
            "xray permits inspection without editing the navigation scene");
    app.terrainWorkspace = true;
    app.rightOrbit = true;
    app.selection = EditTarget::none;
    input.leftClicked = false;
    input.rightReleased = true;
    sceneViewportInput(app, input);
    require(app.selection == EditTarget::none && app.popup == EditTarget::none,
            "orbit release must not select or open a popup in the terrain editor");
    app.rightOrbit = false;
    sceneViewportInput(app, input);
    require(app.selection == EditTarget::agent && app.popup == EditTarget::agent,
            "right-click selection must open the actor popup after orbit has ended");
}
void compactBodySelection() {
    std::size_t count{};
    for (float scale : {.5F, 1.F, 2.F})
        for (auto kind : {BodyKind::capsule, BodyKind::box}) {
            Application app;
            app.document.actors.resize(1);
            auto& actor = app.document.actors.front();
            actor.body = kind;
            actor.profile.radius = .4F * scale;
            actor.profile.height = .5F * scale;
            actor.start = {0, 0, scale};
            app.document.view.selectedActor = -1;
            const selection::PointerInput input{
                Vec3{-2, 0, .9F} * scale, {1, 0, 0}, std::nullopt, true};
            sceneViewportInput(app, input);
            require(
                app.document.view.selectedActor == (kind == BodyKind::capsule ? 0 : -1),
                "selection follows the native body below its feet; short boxes remain distinct");
            ++count;
        }
    std::cout << "compact_body_selection_cases=" << count << '\n';
}
void actionSettingsInput() {
    Application app;
    app.document.actors.resize(2);
    const auto other = app.document.actors[1].actionSettings;
    auto& io = ImGui::GetIO();
    ImVec2 origin{};
    const auto frame = [&](float x, float y, bool down) {
        io.AddMousePosEvent(x, y);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({600, 600});
        ImGui::Begin("Action settings test",
                     nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings);
        origin = ImGui::GetCursorScreenPos();
        ImGui::SetNextItemOpen(true, ImGuiCond_Always);
        if (drawActorActionControls(app.document.actors[0]))
            app.changed();
        ImGui::End();
        ImGui::EndFrame();
    };
    frame(-100, -100, false);
    frame(-100, -100, false);
    const auto edit = [&](int row, const char* text) {
        const float x = origin.x + 80;
        const float y = origin.y + ImGui::GetTextLineHeightWithSpacing()
                        + static_cast<float>(row) * ImGui::GetFrameHeightWithSpacing()
                        + ImGui::GetFrameHeight() * .5F;
        frame(x, y, false);
        frame(x, y, true);
        frame(x, y, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, true);
        io.AddKeyEvent(ImGuiKey_A, true);
        frame(x, y, false);
        io.AddKeyEvent(ImGuiKey_A, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        io.AddInputCharactersUTF8(text);
        frame(x, y, false);
        io.AddKeyEvent(ImGuiKey_Enter, true);
        frame(x, y, false);
        io.AddKeyEvent(ImGuiKey_Enter, false);
        frame(x, y, false);
    };
    edit(0, "12.5");
    require(app.document.actors[0].actionSettings.timeoutSeconds == 12.5F,
            "real float control preserves the user choice");
    edit(3, "32");
    require(app.document.actors[0].actionSettings.maximumActionPoints == 32,
            "real integral point control preserves the user choice");
    edit(7, "0.5");
    require(app.document.actors[0].actionSettings.accessProjectionCells == .5F,
            "real projection control preserves the authored-access permission");
    require(app.document.actors[1].actionSettings == other && app.document.revision > 0,
            "action edit invalidates the scene and preserves the other actor");
    std::cout << "action_controls_float=2 count=1 source_invalidated=1 other_preserved=1\n";
}
void capabilityInput() {
    Application app;
    app.document.actors.resize(2);
    app.document.actors[0].capabilities.jump = true;
    const auto other = app.document.actors[1].capabilities;
    const auto initial = app.document.ground.maximumJumpRise;
    auto& io = ImGui::GetIO();
    ImVec2 origin{};
    const auto frame = [&](float x, float y, bool down) {
        io.AddMousePosEvent(x, y);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({600, 600});
        ImGui::Begin("Agent capabilities test",
                     nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings);
        origin = ImGui::GetCursorScreenPos();
        drawAgentCapabilities(app, app.document.actors[0]);
        ImGui::End();
        ImGui::EndFrame();
    };
    frame(-100, -100, false);
    // Two section rows, flight/mode controls and four preceding movement controls.
    const float y = origin.y + 2 * ImGui::GetTextLineHeightWithSpacing()
                    + 6 * ImGui::GetFrameHeightWithSpacing() + ImGui::GetFrameHeight() * .5F;
    frame(origin.x + 80, y, false);
    frame(origin.x + 80, y, true);
    frame(origin.x + 180, y, true);
    frame(origin.x + 180, y, false);
    require(app.document.actors[0].capabilities.customLimits
                && app.document.actors[0].capabilities.jumpRise > initial,
            "dragging the real jump-height control must update the selected agent");
    require(app.document.actors[1].capabilities == other,
            "UI edit must preserve the other agent's limits");
    require(app.document.revision > 0, "capability edit must invalidate the navigation build");
    const float flightY = origin.y + ImGui::GetFrameHeight() * .5F;
    frame(origin.x + 10, flightY, false);
    frame(origin.x + 10, flightY, true);
    frame(origin.x + 10, flightY, false);
    const auto volume = rgn::navigation_domains::volume;
    require(app.document.actors[0].profile.supports(volume)
                && !app.document.actors[1].profile.supports(volume),
            "flight checkbox must grant the domain to only the selected agent");
    frame(origin.x + 10, flightY, true);
    frame(origin.x + 10, flightY, false);
    require(!app.document.actors[0].profile.supports(volume),
            "flight checkbox must revoke the domain");
}
void timelineControls() {
    Application app;
    app.document.actors.push_back({});
    app.document.procedural.terrain.amplitude = 0;
    app.document.generate();
    app.document.actors[0].start = {-4, 0, 0};
    app.document.actors[0].goal = {4, 0, 0};
    require(app.runner.rebuild(app.document), "timeline controls fixture");
    auto& io = ImGui::GetIO();
    ImVec2 origin{};
    const auto frame = [&](float x, float y, bool down) {
        io.AddMousePosEvent(x, y);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({780, 300});
        ImGui::Begin("Timeline controls test", nullptr, ImGuiWindowFlags_NoTitleBar);
        origin = ImGui::GetCursorScreenPos();
        drawRunnerControls(app);
        ImGui::End();
        ImGui::EndFrame();
    };
    frame(-100, -100, false);
    app.timelineIndex = 0;
    app.replaying = true;
    const auto& style = ImGui::GetStyle();
    const float x = origin.x + ImGui::CalcTextSize("Lecture").x + 2 * style.FramePadding.x
                    + style.ItemSpacing.x + 8;
    const float y = origin.y + ImGui::GetFrameHeight() * .5F;
    frame(x, y, false);
    frame(x, y, true);
    frame(x, y, false);
    require(app.runner.report().steps == 1 && app.timelineIndex == -1 && !app.replaying
                && !app.playing && app.requestedTab == 0,
            "timeline step must exit history and advance exactly one live step");
    const auto position = app.runner.actors().front().position;
    app.rebuild();
    require(app.job.active(), "rebuild owns the captured observations until publication");
    frame(x, y, false);
    frame(x, y, true);
    frame(x, y, false);
    require(app.runner.report().steps == 1 && app.runner.actors().front().position == position,
            "timeline step must not advance a group captured by a build worker");
}
void continuationPublicationCase(bool stale, bool reverse, bool foreign = false) {
    Application app;
    app.document.actors.push_back({});
    app.document.procedural.terrain.amplitude = 0;
    app.document.generate();
    app.document.reservationsEnabled = true;
    app.document.ground.maximumInspectionCells = 0;
    app.document.actors.front().start = {reverse ? 4.F : -4.F, 0, 0};
    app.document.actors.front().goal = {reverse ? -4.F : 4.F, 0, 0};
    require(app.runner.rebuild(app.document) && !app.runner.report().failed(),
            "publication fixture builds");
    for (int i = 0; i < 10; ++i)
        require(app.runner.step(app.document), "publication fixture approaches");
    const auto source = app.runner.continuation();
    require(source.has_value(), "publication captures a complete source");
    const auto table = app.runner.actors().front().reservation->table;
    require(app.job.continueBuild(app.document, *source), "publication submits private candidate");
    // Simulate a new host observation while the worker prepares the old source.
    if (stale)
        require(app.runner.step(app.document), "source advances before publication");
    std::optional<Document> previous;
    if (foreign) {
        previous.emplace(std::move(app.document));
        app.document = Document(InitialScene::empty);
        app.document.actors = previous->actors;
        app.document.revision = previous->revision;
    }
    const auto observed = app.runner.actors().front().observedMovement();
    const auto seconds = app.runner.seconds;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
    while (app.job.active() && std::chrono::steady_clock::now() < deadline) {
        app.pollJob();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    require(!app.job.active(), "publication job completed");
    require(app.runner.seconds == seconds
                && app.runner.actors().front().position == observed.position
                && app.runner.actors().front().velocity == observed.velocity
                && app.runner.actors().front().acceleration == observed.acceleration,
            "polling never rewinds a complete observation");
    if (foreign) {
        require(app.runner.actors().front().reservation->table == table
                    && !app.runner.current(app.document) && !app.runner.reportCurrent(app.document),
                "foreign document at equal revision cannot publish the old job's authority");
        app.document = std::move(*previous);
    } else if (stale)
        require(!app.error.empty() && app.runner.actors().front().reservation->table == table,
                "stale worker cannot transfer execution authority");
    else
        require(app.error.empty() && app.runner.actors().front().reservation->table != table,
                "fresh worker publishes its new execution authority");
    for (int i = 0; i < 3000 && !app.runner.actors().front().arrived; ++i)
        require(app.runner.step(app.document) && !app.runner.report().failed(),
                "published authority continues");
    require(app.runner.actors().front().arrived && app.runner.actors().front().velocity == Vec3{}
                && app.runner.actors().front().acceleration == Vec3{},
            "published authority reaches rest");
}
void continuationPublication() {
    for (const bool stale : {false, true})
        for (const bool reverse : {false, true})
            continuationPublicationCase(stale, reverse);
    for (bool reverse : {false, true})
        continuationPublicationCase(false, reverse, true);
    std::cout
        << "application_fresh_publication=2 stale_refusal=2 foreign_source_refusal=2 arrivals=6\n";
}
} // namespace
int main(int argc, char** argv) {
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800, 600};
    io.DeltaTime = 1.F / 60;
    io.BackendFlags = ImGuiBackendFlags_RendererHasTextures;
    io.Fonts->AddFontDefault();
    if (argc == 2 && std::string_view(argv[1]) == "--action-settings") {
        try {
            actionSettingsInput();
        } catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
            ImGui::DestroyContext();
            return EXIT_FAILURE;
        }
        ImGui::DestroyContext();
        return EXIT_SUCCESS;
    }
    int failures{};
    for (const auto test : {startPose,
                            navigationReadOnly,
                            emptyStartup,
                            timelineSelection,
                            capabilityInput,
                            selectionCommands,
                            selectionOcclusion,
                            compactBodySelection,
                            timelineControls,
                            continuationPublication}) {
        try {
            test();
        } catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
            ++failures;
        }
    }
    ImGui::DestroyContext();
    if (failures)
        return EXIT_FAILURE;
    std::cout << "ImGui agent input contracts passed\n";
    return EXIT_SUCCESS;
}
