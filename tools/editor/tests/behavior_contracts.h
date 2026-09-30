#pragma once
#include <bts_editor/scene/scene_io.h>
#include <cmath>
#include <filesystem>
#include <stdexcept>

#include <bts_editor/actors/body.h>
#include <bts_editor/behavior.h>
#include <bts_editor/document.h>
#include <bts_editor/runner.h>

#include "assertions.h"

namespace editor_tests {
inline void behaviorContracts(const std::filesystem::path& output = {}) {
    using namespace bts_editor;
    for (const auto kind : {BehaviorKind::once,
                            BehaviorKind::pingPong,
                            BehaviorKind::patrol,
                            BehaviorKind::loop,
                            BehaviorKind::circle,
                            BehaviorKind::idle}) {
        Document document;
        document.procedural.terrain.amplitude = 0;
        document.generate();
        auto& definition = document.actors.front();
        definition.start = {-4, -4, 0};
        definition.goal = {4, -4, 0};
        definition.behavior.kind = kind;
        definition.behavior.cycles = 2;
        definition.behavior.pauseSeconds = .1F;
        definition.behavior.points = {{4, -4, 0}, {4, 4, 0}, {-4, 4, 0}};
        if (kind == BehaviorKind::circle)
            definition.start = {5, 0, 0};
        Runner runner;
        require(runner.rebuild(document), "behavior build");
        const auto first = runner.actors().front().position;
        for (int frame = 0; frame < 6000; ++frame) {
            const auto previous = runner.actors().front().position;
            if (!runner.step(document)) {
                const auto& failed = runner.actors().front();
                throw std::runtime_error(
                    "behavior " + std::to_string(static_cast<int>(kind)) + " frame "
                    + std::to_string(frame) + " leg " + std::to_string(failed.completedLegs)
                    + " position " + std::to_string(previous.x) + "," + std::to_string(previous.y)
                    + "," + std::to_string(previous.z) + " route-start "
                    + std::to_string(failed.route.path.points.front().position.x) + ","
                    + std::to_string(failed.route.path.points.front().position.y) + ","
                    + std::to_string(failed.route.path.points.front().position.z) + " "
                    + runner.message + " " + failed.status);
            }
            require((runner.actors().front().position - previous).length()
                        <= definition.profile.maximumSpeed * Runner::timeStep + .001F,
                    "behavior teleported between legs");
        }
        const auto& actor = runner.actors().front();
        if (kind == BehaviorKind::idle)
            require(actor.position == first && actor.completedLegs == 0, "idle actor moved");
        else if (kind == BehaviorKind::once)
            require(actor.arrived && actor.completedLegs == 1, "legacy one-shot changed");
        else
            require(actor.arrived && actor.completedCycles == 2
                        && actor.completedLegs == 2 * actor.targets.size(),
                    "repeat program did not finish two cycles");
        require(runner.reset(document) && runner.actors().front().completedLegs == 0,
                "reset did not clear behavior progress");
        const auto path = std::filesystem::temp_directory_path() / "bts-editor-behavior.json";
        saveDocument(document, path);
        const auto loaded = loadDocument(path);
        require(loaded.actors.front().behavior.kind == kind
                    && loaded.actors.front().behavior.points == definition.behavior.points,
                "behavior persistence");
        std::filesystem::remove(path);
        if (!output.empty() && kind == BehaviorKind::patrol)
            saveDocument(document, output / "agent-patrol.json");
        if (!output.empty() && kind == BehaviorKind::circle)
            saveDocument(document, output / "agent-circle.json");
    }
    for (const auto body : {BodyKind::capsule, BodyKind::box})
        for (const float height : {.5F, 2.F, 4.F}) {
            const auto mesh = actorBodyGeometry(body, {1, 2, 3}, .4F, height);
            auto bounds = mesh.front().bounds();
            for (const auto& triangle : mesh) {
                require(triangle.normal().finite() && triangle.normal().length() > .99F,
                        "degenerate body triangle");
                bounds = bounds.merged(triangle.bounds());
            }
            const auto expected = actorBounds({1, 2, 3}, .4F, height);
            require((bounds.min - expected.min).length() < 1.e-5F
                        && (bounds.max - expected.max).length() < 1.e-5F,
                    "body differs from native agent dimensions");
        }
    {
        Document document;
        document.procedural.terrain.amplitude = 0;
        document.generate();
        auto& actor = document.actors.front();
        actor.start = {-2, 0, 0};
        actor.goal = {2, 0, 0};
        actor.behavior.kind = BehaviorKind::pingPong;
        Runner runner;
        require(runner.rebuild(document), "unbounded behavior build");
        for (int frame = 0; frame < 1800; ++frame)
            require(runner.step(document), "unbounded behavior step");
        require(runner.actors().front().completedCycles > 2 && !runner.actors().front().parked,
                "unbounded program stopped");
        actor.behavior.kind = BehaviorKind::loop;
        actor.behavior.points = {{0, 0, 0}, {1000, 1000, 0}};
        ++document.revision;
        require(runner.rebuild(document), "unreachable next leg build");
        for (int frame = 0; frame < 600; ++frame)
            require(runner.step(document), "unreachable leg must park safely");
        require(runner.actors().front().completedLegs == 1 && runner.actors().front().parked
                    && !runner.actors().front().runnable,
                "unreachable target was skipped or reported as arrived");
    }
    {
        Document document;
        document.procedural.terrain.amplitude = 0;
        document.generate();
        auto& first = document.actors.front();
        first.body = BodyKind::box;
        first.start = {-8, -1, 0};
        first.goal = {8, 1, 0};
        auto second = first;
        second.body = BodyKind::capsule;
        second.start = {8, -1, 0};
        second.goal = {-8, 1, 0};
        document.actors.push_back(second);
        Runner runner;
        require(runner.rebuild(document), "mixed native bodies build");
        for (int frame = 0; frame < 1800; ++frame)
            require(runner.step(document), "mixed bodies leave Ground support");
        require(runner.minimumSeparation >= -.001F, "native box/capsule envelopes overlap");
        require(bodyClearanceRadius(BodyKind::box, .4F, 1.8F, true) > .56F,
                "box diagonal missing from Ground clearance");
    }
    for (const auto body : {BodyKind::capsule, BodyKind::box}) {
        Document document;
        document.procedural.terrain.amplitude = 0;
        document.generate();
        auto& definition = document.actors.front();
        definition.navigationDomain = beyond_the_stars::navigation_domains::volume;
        definition.profile.domains = {beyond_the_stars::navigation_domains::volume};
        definition.body = body;
        const auto height =
            bodyClearanceRadius(body, definition.profile.radius, definition.profile.height, false)
            + document.voxelSize;
        definition.start = {-4, 0, height};
        definition.goal = {4, 0, height};
        definition.behavior.kind = BehaviorKind::pingPong;
        definition.behavior.cycles = 1;
        Runner runner;
        require(runner.rebuild(document) && runner.actors().front().runnable,
                "Volume body route refused");
        for (int frame = 0; frame < 1800; ++frame)
            require(runner.step(document), "Volume body leaves its navigation envelope");
        require(runner.actors().front().completedLegs == 2,
                "Volume body did not complete both directions");
    }
    if (!output.empty()) {
        Document gallery;
        gallery.procedural.terrain.amplitude = 0;
        gallery.generate();
        gallery.view.visible[static_cast<std::size_t>(Layer::regions)] = false;
        auto& patrol = gallery.actors.front();
        patrol.name = "Patrouille";
        patrol.start = {-9, -9, 0};
        patrol.behavior.kind = BehaviorKind::patrol;
        patrol.behavior.points = {{-3, -9, 0}, {-3, -3, 0}, {-9, -3, 0}};
        ActorDefinition shuttle;
        shuttle.name = "Navette";
        shuttle.start = {4, -8, 0};
        shuttle.goal = {12, -8, 0};
        shuttle.body = BodyKind::box;
        shuttle.behavior.kind = BehaviorKind::pingPong;
        gallery.actors.push_back(shuttle);
        ActorDefinition circle;
        circle.name = "Circuit";
        circle.start = {11, 7, 0};
        circle.behavior.kind = BehaviorKind::circle;
        circle.behavior.center = {8, 7, 0};
        circle.behavior.radius = 3;
        gallery.actors.push_back(circle);
        ActorDefinition idle;
        idle.name = "Immobile";
        idle.start = {-8, 8, 0};
        idle.behavior.kind = BehaviorKind::idle;
        gallery.actors.push_back(idle);
        saveDocument(gallery, output / "agent-gallery.json");
        const auto loaded = loadDocument(output / "agent-gallery.json");
        require(loaded.actors[1].body == BodyKind::box, "body persistence");
    }
}
} // namespace editor_tests
