#pragma once
#include <bts_editor/reporting/report_io.h>
#include <filesystem>
#include <string>
#include <utility>

#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>

#include "assertions.h"

namespace editor_tests {
inline void startContracts(const std::filesystem::path& output) {
    using namespace bts_editor;
    for (const auto body : {BodyKind::capsule, BodyKind::box}) {
        const std::string suffix = body == BodyKind::capsule ? "capsule" : "box";
        Document document(InitialScene::empty);
        ActorDefinition actor;
        actor.body = body;
        actor.start = {-6, 0, 0};
        actor.goal = {6, 0, 0};
        document.actors = {actor, actor};
        Runner runner;
        for (int direction = 0; direction < 2; ++direction) {
            require(runner.rebuild(document), "overlapping starts remain inspectable");
            require(runner.report().agents[0].bodyFailed && runner.report().agents[1].bodyFailed,
                    "both initial bodies must be audited");
            const auto position = runner.actors()[0].position;
            require(!runner.step(document), "overlapping starts must refuse the first step");
            require(runner.seconds == 0 && runner.report().steps == 0
                        && runner.actors()[0].position == position
                        && runner.timeline().frames().size() == 1,
                    "refused start must publish no movement or additional frame");
            require(!runner.actors()[0].runnable && !runner.actors()[1].runnable
                        && runner.report().navigation() == RunVerdict::failed,
                    "invalid starts cannot remain ready or running");
            require(runner.reset(document) && !runner.step(document),
                    "reset must not bypass initial admission");
            for (auto& definition : document.actors)
                std::swap(definition.start, definition.goal);
            ++document.revision;
        }
        require(runner.rebuild(document), "overlap report rebuild");
        saveRunReport(document, runner, output / ("overlapping-start-" + suffix + ".json"));
        document.actors[1].enabled = false;
        ++document.revision;
        require(runner.rebuild(document) && !runner.report().failed() && runner.step(document),
                "disabled actors must not prevent a valid start");

        // A stationary actor has no path projection to hide an embedded source pose.
        document.actors.resize(1);
        document.actors[0].behavior.kind = BehaviorKind::idle;
        document.actors[0].start = {0, 0, 0};
        document.addBox({0, 0, 1}, {.1F, 4, 2});
        for (const float radius : {.2F, .8F}) {
            document.actors[0].profile.radius = radius;
            document.actors[0].profile.height = 4 * radius;
            ++document.revision;
            require(runner.rebuild(document) && runner.report().agents[0].bodyFailed,
                    "source terrain must check the actual body dimensions");
            require(!runner.step(document) && runner.seconds == 0,
                    "embedded stationary bodies also prevent starting");
        }
        saveRunReport(document, runner, output / ("embedded-start-" + suffix + ".json"));
        require(document.undo() && runner.rebuild(document) && !runner.report().failed()
                    && runner.step(document),
                "undoing the blocking terrain must restore admission");

        document.actors[0].profile.radius = .4F;
        document.actors[0].profile.height = 1;
        document.addBox({0, 0, 2}, {4, 4, .2F});
        require(runner.rebuild(document) && !runner.report().failed() && runner.step(document),
                "short body fits under the ceiling");
        document.actors[0].profile.height = 3;
        ++document.revision;
        require(runner.rebuild(document) && runner.report().agents[0].bodyFailed
                    && !runner.step(document) && runner.seconds == 0,
                "increasing height must refuse a start through the same ceiling");
        saveRunReport(document, runner, output / ("ceiling-start-" + suffix + ".json"));
        document.actors[0].navigationDomain = beyond_the_stars::navigation_domains::volume;
        document.actors[0].profile.domains = {beyond_the_stars::navigation_domains::volume};
        ++document.revision;
        require(runner.rebuild(document) && runner.report().agents[0].bodyFailed
                    && !runner.step(document),
                "Volume must enforce the same initial body admission");
    }
}
} // namespace editor_tests
