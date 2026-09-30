#include <beyond_the_stars/navigation/foundation/navigation_domain.h>

#include <cstdlib>
#include <exception>
#include <imgui.h>
#include <iostream>

#include <bts_editor/application.h>
#include <bts_editor/scene/document.h>
#include <bts_editor/scene/editing/scene_edit.h>

#include "assertions.h"

namespace {
using namespace bts_editor;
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
    const auto volume = beyond_the_stars::navigation_domains::volume;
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
} // namespace
int main() {
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800, 600};
    io.DeltaTime = 1.F / 60;
    io.BackendFlags = ImGuiBackendFlags_RendererHasTextures;
    io.Fonts->AddFontDefault();
    int failures{};
    for (const auto test : {startPose,
                            navigationReadOnly,
                            emptyStartup,
                            timelineSelection,
                            capabilityInput,
                            timelineControls}) {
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
