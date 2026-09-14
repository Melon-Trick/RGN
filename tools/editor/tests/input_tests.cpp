#include <cstdlib>
#include <exception>
#include <imgui.h>
#include <iostream>

#include <bts_editor/application.h>
#include <bts_editor/document.h>
#include <bts_editor/scene_edit.h>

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
    for (const auto test : {startPose, navigationReadOnly, emptyStartup}) {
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
