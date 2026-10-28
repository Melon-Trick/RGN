#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

#include <rgn_editor/geometry/scene_object.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/runner_continuation.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "assertions.h"

using namespace rgn_editor;
using editor_tests::require;
namespace {
void rejectStale(Runner& runner, const Document& scene, const RunnerContinuation& source) {
    const auto physical = runner.actors().front().observedMovement();
    const auto now = runner.seconds;
    const auto* owner = runner.actors().front().actions.get();
    const auto completed = runner.actors().front().previousActions
                           + runner.actors().front().actions->completedActions();
    require(!runner.continuationCurrent(source) && !runner.rebuild(scene, &source),
            "an earlier continuation cannot replace the current execution");
    require(runner.seconds == now && runner.actors().front().actions.get() == owner
                && runner.actors().front().position == physical.position
                && runner.actors().front().velocity == physical.velocity
                && runner.actors().front().acceleration == physical.acceleration
                && runner.actors().front().previousActions
                           + runner.actors().front().actions->completedActions()
                       == completed,
            "stale continuation refusal preserves time, motion, count and action authority");
}
void exercise(Document scene, const std::filesystem::path& output) {
    scene.reservationsEnabled = true;
    scene.reservationRecovery.steps(7200).hold(2).delay().orders(2);
    scene.reservationDelaySteps = 600;
    scene.ground.maximumInspectionCells = 0;
    Runner runner;
    require(runner.rebuild(scene) && !runner.report().failed(), "initial action route");
    saveRunReport(
        scene, runner, output.parent_path() / (output.stem().string() + "-initial.json"), true);
    for (int i = 0; i < 30 && runner.actors().front().velocity == Vec3{}; ++i)
        require(runner.step(scene), "approach");
    const auto observation = runner.actors().front().observedMovement();
    require(observation.velocity != Vec3{}, "moving observation");
    const auto capture = runner.continuation();
    require(capture.has_value(), "composite route can be rebuilt before action engagement");
    const double time = runner.seconds;
    auto blocked = scene.snapshot();
    blocked.addObject(makeObject(ObjectKind::box, observation.position + Vec3{0, 0, .9F}));
    require(!runner.rebuild(blocked, &*capture), "overlapping edit refuses candidate");
    require(runner.seconds == time && runner.actors().front().position == observation.position
                && runner.actors().front().velocity == observation.velocity
                && runner.actors().front().acceleration == observation.acceleration,
            "refused edit preserves complete live observation");
    scene.addObject(makeObject(ObjectKind::box, {0, 8, 1}));
    require(runner.rebuild(scene, &*capture) && !runner.report().failed(),
            "edited composite route admitted");
    require(runner.seconds == time && runner.actors().front().position == observation.position
                && runner.actors().front().velocity == observation.velocity
                && runner.actors().front().acceleration == observation.acceleration,
            "new route retains momentum and time");
    rejectStale(runner, scene, *capture);
    const auto actionSource = runner.continuation();
    require(actionSource && runner.continuationCurrent(*actionSource),
            "fresh edited source is current");
    require(runner.step(scene), "advance after capture");
    rejectStale(runner, scene, *actionSource);
    bool engaged = false, continuedAfterAction = false;
    bool rejectedStaleCapture = false;
    for (int tick = 0; tick < 7200 && runner.report().navigation() != RunVerdict::succeeded;
         ++tick) {
        const auto& actor = runner.actors().front();
        if (actor.actionPosition) {
            require(!runner.continuation(), "engaged action cannot be geometrically replaced");
            if (!rejectedStaleCapture) {
                rejectStale(runner, scene, *actionSource);
                rejectedStaleCapture = true;
            }
            engaged = true;
        }
        const auto completed = actor.actions->completedActions() + actor.previousActions;
        if (!continuedAfterAction && completed > 0 && actor.actions->canWait() && !actor.arrived) {
            const auto after = runner.continuation();
            require(after.has_value(), "post-landing continuation");
            rejectStale(runner, scene, *actionSource);
            require(runner.rebuild(scene, &*after) && !runner.report().failed(),
                    "replan after landing");
            require(runner.actors().front().previousActions == completed,
                    "reconstruction preserves completed action count");
            continuedAfterAction = true;
        }
        if (!runner.step(scene)) {
            saveRunReport(scene, runner, output, true);
            std::cerr << runner.message << '\n';
            require(false, "edited route executes with body/contact audits");
        }
    }
    require(engaged && rejectedStaleCapture && continuedAfterAction
                && runner.report().navigation() == RunVerdict::succeeded
                && !runner.report().failed(),
            "edited composite route arrives");
    require(runner.actors().front().velocity == Vec3{}
                && runner.actors().front().acceleration == Vec3{},
            "physical terminal rest");
    saveRunReport(scene, runner, output, true);
    std::cout << "source_replaced=1 observation_advanced=1 action_engaged=1 action_completed=1 "
                 "arrival=1\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "campaign and report directories");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        for (const std::string name : {"ladder-loading-dock", "parkour-islands"})
            for (const bool reverse : {false, true}) {
                auto scene = loadDocument(std::filesystem::path(argv[1]) / (name + ".json"));
                scene.name += reverse ? " / retour" : " / aller";
                if (reverse)
                    for (auto& actor : scene.actors)
                        std::swap(actor.start, actor.goal);
                std::cout << name << " reverse=" << reverse << '\n';
                exercise(std::move(scene),
                         output / (name + (reverse ? "-reverse.json" : "-forward.json")));
            }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
