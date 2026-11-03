#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <rgn_editor/action_session.h>
#include <rgn_editor/actors/runtime/admission.h>
#include <rgn_editor/actors/runtime/observation.h>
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
struct FrozenFrame {
    double seconds;
    std::size_t steps;
    std::vector<ActorObservation> observations;
    std::vector<const ActionSession*> actions;
    std::vector<std::vector<Vec3>> trails;
    explicit FrozenFrame(const Runner& runner)
        : seconds(runner.seconds), steps(runner.report().steps) {
        for (const auto& actor : runner.actors()) {
            observations.push_back(captureActorObservation(actor));
            actions.push_back(actor.actions.get());
            trails.push_back(actor.trail);
        }
    }
    void unchanged(const Runner& runner) const {
        require(seconds == runner.seconds && steps == runner.report().steps
                    && observations.size() == runner.actors().size(),
                "refusal preserves frame clock and actor extent");
        for (std::size_t i = 0; i < observations.size(); ++i)
            require(matchesActorObservation(runner.actors()[i], observations[i])
                        && actions[i] == runner.actors()[i].actions.get()
                        && trails[i] == runner.actors()[i].trail,
                    "refusal preserves complete observations, action authority and trails");
    }
};
void configure(Document& scene) {
    scene.reservationsEnabled = true;
    scene.reservationRecovery.steps(7200).hold(2).delay().orders(2);
    scene.reservationDelaySteps = 600;
    scene.ground.maximumInspectionCells = 0;
}
void rejectForeignDocument(Document scene) {
    scene.ground.maximumInspectionCells = 0;
    Runner runner;
    require(runner.rebuild(scene) && !runner.report().failed(), "source scene admitted");
    Document foreign(InitialScene::empty);
    foreign.actors = scene.actors;
    foreign.revision = scene.revision;
    require(!runner.current(foreign) && !runner.reportCurrent(foreign),
            "distinct documents with equal revisions cannot share navigation or report authority");
    const FrozenFrame before(runner);
    require(!runner.step(foreign) && !runner.reset(foreign), "foreign step/reset are refused");
    before.unchanged(runner);
    auto copy = scene;
    auto snapshot = scene.snapshot();
    require(runner.current(copy) && runner.current(snapshot) && runner.reportCurrent(snapshot),
            "value copies and worker snapshots retain the source identity");
    require(runner.step(snapshot), "the actual source snapshot still advances");
    std::cout << "document_source_independent=1 copies=2 foreign_requests=2\n";
}
void sourceCaptureAndLifetime(Document scene, const std::filesystem::path& file) {
    configure(scene);
    saveDocument(scene, file);
    auto loaded = loadDocument(file);
    loaded.revision = scene.revision;
    Runner source, foreign;
    require(source.rebuild(scene) && foreign.rebuild(loaded), "two independent source runners");
    const auto capture = foreign.continuation();
    require(capture.has_value(), "foreign source is independently continuable");
    const FrozenFrame before(source);
    require(!source.continuationCurrent(*capture) && !source.rebuild(scene, &*capture),
            "a foreign continuation cannot replace an equal-clock actor configuration");
    before.unchanged(source);
    Runner retained;
    std::weak_ptr<const DocumentSourceIdentity> weak;
    {
        auto temporary = loadDocument(file);
        weak = temporary.sourceIdentity();
        require(retained.rebuild(temporary), "temporary document admitted");
    }
    require(!weak.expired() && !retained.current(loaded) && !retained.reportCurrent(loaded),
            "runner/report pins prevent identity reuse after source document destruction");
    retained = Runner{};
    require(weak.expired(), "source pin is reclaimed after its last owner");
    auto invalid = loadDocument(file);
    invalid.triangles.front().a.x = std::numeric_limits<float>::quiet_NaN();
    Runner refused;
    require(!refused.rebuild(invalid) && refused.reportCurrent(invalid) && !refused.current(invalid)
                && !refused.reportCurrent(loaded),
            "failed-build report has its own source pin without a valid execution source");
    std::cout << "document_source_continuation=1 lifetime=1 failed_report=1\n";
}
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
    configure(scene);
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
enum class Mutation {
    geometry,
    body
};
void mutateEngaged(Document scene, Mutation kind, const std::filesystem::path& output) {
    configure(scene);
    Runner runner;
    require(runner.rebuild(scene) && !runner.report().failed(), "mutation journey admitted");
    const auto capture = runner.continuation();
    require(capture.has_value(), "pre-action source captured");
    for (int tick = 0; tick < 7200 && !runner.actors().front().actionPosition; ++tick)
        require(runner.step(scene), "advance to active action");
    require(runner.actors().front().actionPosition.has_value(), "action actually engaged");
    const FrozenFrame before(runner);
    if (kind == Mutation::geometry) {
        scene.addObject(
            makeObject(ObjectKind::box, runner.actors().front().position + Vec3{0, 0, .9F}));
    } else {
        scene.actors.front().profile.radius *= .75F;
        ++scene.revision;
    }
    require(!runner.current(scene) && !runner.reportCurrent(scene) && !runner.step(scene),
            "changed source version cannot advance the old action or report");
    before.unchanged(runner);
    require(!runner.rebuild(scene, &*capture), "engaged action refuses geometric continuation");
    before.unchanged(runner);
    if (kind == Mutation::geometry) {
        require(scene.undo(), "remove the obstructing edit explicitly");
        require(!runner.step(scene), "undo is a new version and cannot renew the old grant");
        before.unchanged(runner);
    }
    // Explicit simulator reset, not an airborne physical replan or contact impulse.
    require(runner.rebuild(scene) && !runner.report().failed(),
            "explicit reset admits current world");
    require(runner.seconds == 0 && runner.current(scene), "reset owns the new source version");
    for (int tick = 0; tick < 7200 && runner.report().navigation() != RunVerdict::succeeded; ++tick)
        require(runner.step(scene), "explicitly reset journey executes");
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed()
                && runner.actors().front().velocity == Vec3{}
                && runner.actors().front().acceleration == Vec3{},
            "explicit reset completes at rest under the current world/profile");
    saveRunReport(scene, runner, output, true);
    std::cout << "document_source_mutation=" << (kind == Mutation::geometry ? "geometry" : "body")
              << " refused=1 observation_preserved=1 explicit_reset_arrival=1\n";
}
void mutationVariants(const std::filesystem::path& scenes,
                      const std::filesystem::path& output,
                      const std::string& name,
                      bool reverse) {
    for (auto kind : {Mutation::geometry, Mutation::body}) {
        auto changed = loadDocument(scenes / (name + ".json"));
        if (reverse)
            for (auto& actor : changed.actors)
                std::swap(actor.start, actor.goal);
        mutateEngaged(std::move(changed),
                      kind,
                      output
                          / (name + (reverse ? "-reverse" : "-forward")
                             + (kind == Mutation::geometry ? "-geometry.json" : "-body.json")));
    }
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "campaign and report directories");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        rejectForeignDocument(
            loadDocument(std::filesystem::path(argv[1]) / "ladder-loading-dock.json"));
        sourceCaptureAndLifetime(
            loadDocument(std::filesystem::path(argv[1]) / "ladder-loading-dock.json"),
            output / "source-scene.json");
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
                mutationVariants(std::filesystem::path(argv[1]), output, name, reverse);
            }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
