#pragma once
#include <algorithm>
#include <filesystem>
#include <iostream>

#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/scene_io.h>

#include "assertions.h"

namespace editor_tests {
inline rgn_editor::Document ladderScene(rgn_editor::ObjectTraversal kind) {
    using namespace rgn_editor;
    Document scene(InitialScene::empty);
    scene.replaceGeometry(
        {{{-6, -6, 0}, {6, -6, 0}, {6, 6, 0}}, {{-6, -6, 0}, {6, 6, 0}, {-6, 6, 0}}});
    auto platform = makeObject(ObjectKind::box, {0, 3, 0});
    platform.transform[0] = 8;
    platform.transform[5] = 5;
    platform.transform[10] = 4;
    scene.addObject(platform);
    auto ladder = makeObject(ObjectKind::ladder, {0, .35F, 0});
    ladder.traversal = kind;
    ladder.traversalEntry = {0, -4, 0};
    ladder.traversalExit = {0, 4, 1};
    scene.addObject(ladder);
    scene.actors.push_back({});
    auto& actor = scene.actors.front();
    actor.start = {0, -4, 0};
    actor.goal = {0, 3, 4};
    actor.capabilities.ladder = kind == ObjectTraversal::ladder;
    actor.capabilities.climb = kind == ObjectTraversal::climb;
    actor.capabilities.climbHeight = 4.5F;
    scene.view.visible[static_cast<std::size_t>(Layer::trails)] = true;
    scene.view.visible[static_cast<std::size_t>(Layer::links)] = true;
    return scene;
}
inline std::size_t completeActions(rgn_editor::Runner& runner, const rgn_editor::Document& scene) {
    using namespace rgn_editor;
    for (int step = 0; step < 2400 && runner.report().navigation() == RunVerdict::running; ++step) {
        if (!runner.step(scene) || runner.report().failed()) {
            const auto& failure = runner.report().agents.front().failure;
            if (failure) {
                std::cerr << failure->code.name() << ": " << failure->explanation << " at "
                          << failure->position.x << ',' << failure->position.y << ','
                          << failure->position.z << " from " << runner.actors()[0].position.x << ','
                          << runner.actors()[0].position.y << ',' << runner.actors()[0].position.z
                          << '\n';
            }
            require(false, "action route must remain collision-free");
        }
    }
    require(runner.report().navigation() == RunVerdict::succeeded, "action route must arrive");
    require(runner.actors().front().actions->completedActions() == 1, "one action acknowledged");
    return runner.report().steps;
}
inline void actionContracts(const std::filesystem::path& output) {
    using namespace rgn_editor;
    for (const auto kind : {ObjectTraversal::ladder, ObjectTraversal::climb}) {
        for (const auto body : {BodyKind::capsule, BodyKind::box}) {
            auto scene = ladderScene(kind);
            auto& actor = scene.actors.front();
            actor.body = body;
            Runner runner;
            require(runner.rebuild(scene) && runner.actors().front().runnable,
                    "guided native route");
            const auto steps = completeActions(runner, scene);
            std::cout << "guided kind=" << static_cast<int>(kind)
                      << " body=" << static_cast<int>(body) << " steps=" << steps << '\n';
            if (body == BodyKind::capsule) {
                const auto name = kind == ObjectTraversal::ladder ? "ladder" : "climb";
                saveDocument(scene, output / (std::string(name) + ".json"));
                saveRunReport(scene, runner, output / (std::string(name) + "-report.json"));
                require(
                    loadDocument(output / (std::string(name) + ".json")).objects().back().traversal
                        == kind,
                    "authored action persisted");
            }
            std::swap(actor.start, actor.goal);
            ++scene.revision;
            require(runner.rebuild(scene) && runner.actors().front().runnable,
                    "reverse guided route");
            completeActions(runner, scene);
            actor.capabilities.climb = false;
            actor.capabilities.ladder = false;
            ++scene.revision;
            require(runner.rebuild(scene) && !runner.actors().front().runnable,
                    "rights must refuse same connection in reverse");
        }
    }
    auto scene = ladderScene(ObjectTraversal::climb);
    scene.actors.front().capabilities.climbHeight = 2;
    Runner runner;
    require(runner.rebuild(scene) && !runner.actors().front().runnable,
            "short climb cannot reach four metre ledge");
    scene = ladderScene(ObjectTraversal::ladder);
    scene.actors.front().capabilities.ladderSpeed = 1;
    require(runner.rebuild(scene), "slow ladder build");
    const auto slow = completeActions(runner, scene);
    scene.actors.front().capabilities.ladderSpeed = 3;
    ++scene.revision;
    require(runner.rebuild(scene), "fast ladder build");
    const auto fast = completeActions(runner, scene);
    require(fast < slow, "agent ladder speed must change simulated traversal duration");
    // A foreign body can occupy a rail after static preflight. This must halt the
    // entire candidate frame before publishing any penetrating action pose.
    scene = ladderScene(ObjectTraversal::ladder);
    scene.actors.push_back({});
    auto& blocker = scene.actors.back();
    blocker.start = {0, -.85F, 2};
    blocker.behavior.kind = BehaviorKind::idle;
    require(runner.rebuild(scene) && runner.actors().front().runnable,
            "dynamic blocker scenario builds");
    for (int i = 0; i < 1200 && !runner.report().failed(); ++i)
        if (!runner.step(scene))
            break;
    require(runner.report().agents.front().failure
                && runner.report().agents.front().failure->code.name() == "actor_collision",
            "live rail occupant must fail action");
    require(!BodyAudit::actors(scene.actors[0],
                               runner.actors()[0].position,
                               runner.actors()[0].position,
                               blocker,
                               runner.actors()[1].position,
                               runner.actors()[1].position),
            "rejected action frame cannot publish overlapping bodies");
    saveDocument(scene, output / "ladder-blocked.json");
    saveRunReport(scene, runner, output / "ladder-blocked-report.json");
    scene = ladderScene(ObjectTraversal::ladder);
    scene.addBox({0, -.85F, 3}, {2, 1, .2F});
    require(runner.rebuild(scene) && !runner.actors().front().runnable,
            "blocked overhead rail cannot be admitted");
    require(scene.undo(), "edited action world undo");
    require(runner.rebuild(scene) && runner.actors().front().runnable,
            "undo restores the guided connection");
    completeActions(runner, scene);
    // All authored transforms, including access points, must follow a quarter turn.
    auto geometry = scene.baseGeometry();
    const auto rotate = [](Vec3 p) { return Vec3{-p.y, p.x, p.z}; };
    for (auto& triangle : geometry) {
        triangle.a = rotate(triangle.a);
        triangle.b = rotate(triangle.b);
        triangle.c = rotate(triangle.c);
    }
    auto objects = scene.objects();
    for (auto& object : objects) {
        for (int column = 0; column < 4; ++column) {
            const auto i = static_cast<std::size_t>(column) * 4;
            const float x = object.transform[i];
            object.transform[i] = -object.transform[i + 1];
            object.transform[i + 1] = x;
        }
    }
    scene.setScene(std::move(geometry), std::move(objects));
    scene.actors.front().start = rotate(scene.actors.front().start);
    scene.actors.front().goal = rotate(scene.actors.front().goal);
    require(runner.rebuild(scene) && runner.actors().front().runnable,
            "rotated ladder access follows object transform");
    completeActions(runner, scene);
    // Landing on a surface is not a penetration. Going beyond it still fails.
    Document flat(InitialScene::empty);
    BodyAudit collision(flat.triangles);
    ActorDefinition actor;
    for (const auto body : {BodyKind::capsule, BodyKind::box}) {
        actor.body = body;
        require(!collision.terrain(actor, {0, 0, 1}, {0, 0, 0}), "exact supported landing");
        require(!collision.terrain(actor, {0, 0, 0}, {0, 0, 1}), "vertical floor departure");
        require(!collision.terrain(actor, {0, 0, 0}, {.02F, 0, .01F}),
                "departing floor at a guided bend");
        require(collision.terrain(actor, {0, 0, 1}, {0, 0, -.02F}).has_value(),
                "penetrating landing must fail");
    }
    // The same native gap can be traversed with distinct per-agent jump apexes.
    auto gap = loadDocument(output / "jump-authorized.json");
    float peaks[2]{};
    for (int i = 0; i < 2; ++i) {
        gap.actors.front().capabilities.jumpRise = static_cast<float>(i + 1);
        ++gap.revision;
        require(runner.rebuild(gap) && runner.actors().front().runnable,
                "individual jump height build");
        const auto& path = runner.actors().front().route.path;
        const float takeoffHeight =
            path.points[path.discontinuities.front().entryPathPoint].position.z;
        completeActions(runner, gap);
        for (const auto p : runner.actors().front().trail)
            peaks[i] = std::max(peaks[i], p.z);
        require(peaks[i] - takeoffHeight <= static_cast<float>(i + 1) + .001F,
                "jump apex cannot exceed selected height");
    }
    require(peaks[1] - peaks[0] > .9F, "changing jump height must change the executed trajectory");
    Document shallow(InitialScene::empty);
    shallow.replaceGeometry({{{-1000, -3, -10}, {1000, -3, 10}, {1000, 3, 10}},
                             {{-1000, -3, -10}, {1000, 3, 10}, {-1000, 3, -10}}});
    BodyAudit slopeCollision(shallow.triangles);
    ActorDefinition capsule;
    require(slopeCollision.terrain(capsule, {0, 0, 0}, {300, 0, 0}).has_value(),
            "shallow uphill terrain must not be mistaken for a departing horizontal contact");
    gap.actors.push_back(gap.actors.front());
    // Capability independence requires distinct, physically valid initial poses.
    gap.actors.back().start.y = 1.5F;
    gap.actors.front().capabilities.jumpRise = .1F;
    gap.actors.front().capabilities.jumpSpeed = .5F;
    gap.actors.back().capabilities.jumpRise = 2;
    ++gap.revision;
    require(runner.rebuild(gap) && !runner.actors().front().runnable
                && runner.actors().back().runnable,
            "one agent's denied jump must not change another agent's capabilities");
    // Execute the offset route independently: the denied actor intentionally stops playback.
    gap.actors.erase(gap.actors.begin());
    for (int direction = 0; direction < 2; ++direction) {
        ++gap.revision;
        require(runner.rebuild(gap) && runner.actors().front().runnable,
                "offset jump remains executable in both directions");
        for (int step = 0; step < 1200 && !runner.actors().front().arrived; ++step)
            require(runner.step(gap) && !runner.report().failed(),
                    "offset jump must clear terrain throughout execution");
        require(runner.actors().front().arrived && runner.actors().front().actions
                    && runner.actors().front().actions->completedActions() == 1,
                "offset jump must complete exactly one action and reach its goal");
        saveRunReport(
            gap, runner, output / ("offset-jump-" + std::to_string(direction) + ".json"), true);
        std::swap(gap.actors.front().start, gap.actors.front().goal);
    }
}
} // namespace editor_tests
