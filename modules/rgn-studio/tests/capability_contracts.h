#pragma once
#include <filesystem>
#include <utility>
#include <vector>

#include <rgn_editor/actors/capabilities.h>
#include <rgn_editor/geometry/scene_object.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>

#include "assertions.h"
#include "inspection_contracts.h"

namespace editor_tests {
inline void capabilityContracts(const std::filesystem::path& output) {
    using namespace rgn_editor;
    Document document(InitialScene::empty);
    document.actors.push_back({});
    auto& actor = document.actors.front();
    actor.start = {-3, 0, 0};
    actor.goal = {3, 0, 0};
    Runner runner;
    actor.capabilities.walk = false;
    require(runner.rebuild(document) && !runner.actors().front().runnable
                && runner.report().agents.front().failure->code.name() == "capability_denied",
            "disabled walk must reject an otherwise reachable route");
    actor.capabilities.walk = true;
    document.replaceGeometry({{{-6, -3, 0}, {-1, -3, 0}, {-1, 3, 0}},
                              {{-6, -3, 0}, {-1, 3, 0}, {-6, 3, 0}},
                              {{1, -3, 0}, {6, -3, 0}, {6, 3, 0}},
                              {{1, -3, 0}, {6, 3, 0}, {1, 3, 0}}});
    document.ground.maximumGeneratedLinks = 256;
    document.ground.maximumJumpDistance = 4;
    document.ground.maximumJumpRise = 2;
    document.ground.maximumFallDistance = 4;
    require(runner.rebuild(document) && !runner.actors().front().route,
            "jump disabled must remove gap shortcuts from this agent's bake");
    actor.capabilities.jump = true;
    actor.capabilities.customLimits = true;
    ++document.revision;
    require(runner.rebuild(document) && runner.actors().front().route
                && !runner.actors().front().route.path.discontinuities.empty(),
            "jump permission must expose a real generated native link");
    require(runner.actors().front().runnable && runner.actors().front().actions,
            "allowed link must use the native action session");
    for (int step = 0; step < 1200 && runner.report().navigation() == RunVerdict::running; ++step)
        require(runner.step(document) && !runner.report().failed(), "jump execution body sweep");
    require(runner.report().navigation() == RunVerdict::succeeded
                && runner.actors().front().actions->completedActions() == 1,
            "jump must land, acknowledge the action and finish its native route");
    saveDocument(document, output / "jump-authorized.json");
    saveRunReport(document, runner, output / "jump-report.json");
    const auto restored = loadDocument(output / "jump-authorized.json");
    require(restored.actors.front().capabilities == actor.capabilities,
            "capabilities must survive scene and report persistence");
    actor.capabilities.customLimits = true;
    actor.capabilities.jumpDistance = .1F;
    ++document.revision;
    require(runner.rebuild(document) && !runner.actors().front().route,
            "short jump range must remove an unreachable gap");
    auto lowered = document.baseGeometry();
    for (auto& triangle : lowered)
        if (triangle.a.x > 0)
            triangle.a.z = triangle.b.z = triangle.c.z = -2;
    document.replaceGeometry(std::move(lowered));
    actor.goal.z = -2;
    actor.capabilities.customLimits = false;
    actor.capabilities.jump = false;
    actor.capabilities.drop = true;
    require(runner.rebuild(document) && runner.actors().front().route
                && !runner.actors().front().route.path.discontinuities.empty(),
            "fall-only agent must find a real downward native link");
    saveDocument(document, output / "drop-authorized.json");
    std::swap(actor.start, actor.goal);
    ++document.revision;
    require(runner.rebuild(document) && !runner.actors().front().runnable,
            "fall permission cannot authorize the upward jump in reverse");
    actor.capabilities.jump = true;
    actor.capabilities.customLimits = true;
    actor.capabilities.jumpDistance = 4;
    actor.capabilities.jumpRise = 1;
    ++document.revision;
    require(runner.rebuild(document) && !runner.actors().front().route,
            "one metre rise cannot authorize a two metre upward jump");
    actor.capabilities.jumpRise = 3;
    ++document.revision;
    require(runner.rebuild(document) && runner.actors().front().route
                && !runner.actors().front().route.path.discontinuities.empty(),
            "increasing jump rise must admit the actual native upward link");
    Document slope;
    slope.procedural.terrain.amplitude = 0;
    slope.generate();
    slope.addObject(makeObject(ObjectKind::ramp, {}));
    slope.actors.front().start = {0, -5, 0};
    slope.actors.front().goal = {0, 2.4F, 2};
    slope.actors.push_back(slope.actors.front());
    // Compare capabilities without overlapping the two initial bodies.
    slope.actors[1].start.x = 1.5F;
    slope.actors[1].capabilities.customLimits = true;
    slope.actors[1].capabilities.slopeDegrees = 1;
    slope.actors[1].capabilities.stepHeight = 0;
    require(runner.rebuild(slope) && runner.actors()[0].runnable,
            "walkable ramp must preserve the original agent's route");
    require(regionTriangles(runner, 0).size() != regionTriangles(runner, 1).size(),
            "agents with different slope limits must use different walkable surfaces");
    require(!runner.actors()[1].runnable, "restricted agent cannot climb the other agent's ramp");
    saveDocument(slope, output / "agent-limits.json");
}
} // namespace editor_tests
