#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>

#include <rgn_editor/geometry/scene_object.h>
#include <rgn_editor/jobs/scene_job.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_failure_code.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/run_execution.h>
#include <rgn_editor/runner_continuation.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>

#include "assertions.h"
#include "rgn_editor/jobs/scene_preparation.h"
using namespace rgn_editor;
using editor_tests::require;
namespace {
PreparedScene wait(SceneJob& job) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
    while (std::chrono::steady_clock::now() < deadline) {
        if (auto result = job.poll())
            return std::move(*result);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    throw std::runtime_error("scene job timeout");
}
void refusedActorScene(const std::filesystem::path& output, bool flight, bool reverse) {
    using namespace rgn;
    Document scene(InitialScene::empty);
    scene.actors.assign(2, {});
    for (std::size_t index = 0; index < scene.actors.size(); ++index) {
        auto& actor = scene.actors[index];
        const float y = index == 0 ? -3.F : 3.F;
        actor.start = {-4, y, flight ? 4.F : 0.F};
        actor.goal = {4, y, flight ? 4.F : 0.F};
        actor.query.search.allowPartial = false;
        if (flight) {
            actor.navigationDomain = navigation_domains::volume;
            actor.profile.domains = {navigation_domains::volume};
        }
    }
    const std::size_t failed = reverse ? 1U : 0U;
    if (flight)
        scene.actors[failed].profile.domains = {navigation_domains::ground};
    else
        scene.actors[failed].goal.x = reverse ? -64.F : 64.F;
    SceneJob job;
    require(job.build(scene), "submit scene containing a refused actor");
    auto result = wait(job);
    require(result.runner && result.runner->reportCurrent(scene) && result.runner->report().failed()
                && result.runner->report().error.empty(),
            "actor refusal stays in a current per-agent report");
    require(result.error.empty() && !result.initialIntents,
            "actor refusal is not a preparation error or initial-intent opportunity");
    const auto path = output / "refused actor scene.json";
    saveDocument(scene, path);
    require(job.import(path, scene), "import valid scene with refused actor");
    result = wait(job);
    require(result.imported && result.runner && result.error.empty()
                && result.runner->reportCurrent(*result.imported)
                && result.runner->report().failed() && !result.initialIntents,
            "valid imported terrain and actor diagnostics remain editable");
}
void alternateContinuation(const Document&, const Runner&, const RunnerContinuation&);
Document continuationScene(bool reverse, bool flight) {
    using namespace rgn;
    Document scene(InitialScene::empty);
    scene.ground.maximumInspectionCells = 0;
    scene.inspection.capacity(2048);
    scene.reservationsEnabled = true;
    scene.reservationBrakeOnConflict = false;
    scene.reservationRecovery.steps(3000).hold(2).delay();
    scene.reservationDelaySteps = 600;
    scene.actors.assign(2, {});
    if (flight) {
        scene.voxelSize = .5F;
        scene.importedBounds = Aabb{{-16, -16, -2}, {16, 16, 14}};
    }
    for (std::size_t i = 0; i < scene.actors.size(); ++i) {
        auto& actor = scene.actors[i];
        const float y = i == 0 ? -3.F : 3.F;
        actor.start = {reverse ? 8.F : -8.F, y, flight ? 4.F : 0.F};
        actor.goal = {reverse ? -8.F : 8.F, y, flight ? 4.F : 0.F};
        if (flight) {
            actor.navigationDomain = navigation_domains::volume;
            actor.profile.domains = {navigation_domains::volume};
        }
    }
    return scene;
}
void continueAfterEdit(const std::filesystem::path& output, bool reverse, bool flight) {
    auto scene = continuationScene(reverse, flight);
    Runner original;
    require(original.rebuild(scene) && !original.report().failed(), "continuation initial world");
    for (int i = 0; i < 30; ++i)
        require(original.step(scene), "continuation approach");
    const auto snapshot = original.continuation();
    require(snapshot.has_value(), "capture moving reserved group");
    require(original.continuationCurrent(*snapshot), "fresh complete read-set is current");
    alternateContinuation(scene, original, *snapshot);
    const double time = original.seconds;
    const auto first = original.actors()[0].observedMovement();
    require(first.velocity.length() > 0, "continuation must exercise nonzero momentum");
    SceneJob job;
    auto changedAgent = scene.snapshot();
    changedAgent.actors[1].profile.maximumSpeed += 1;
    require(job.continueBuild(changedAgent, *snapshot), "changed actor submission");
    auto prepared = wait(job);
    require(!prepared.runner && !prepared.error.empty(),
            "changed actor cannot inherit another state");
    auto blocked = scene.snapshot();
    auto overlap = makeObject(ObjectKind::box, first.position + Vec3{0, 0, .9F});
    blocked.addObject(overlap);
    require(job.continueBuild(blocked, *snapshot), "blocked continuation submission");
    prepared = wait(job);
    require(!prepared.runner && !prepared.error.empty(),
            "overlapping edit leaves live runner intact");
    require(!original.rebuild(blocked, &*snapshot), "direct headless continuation refuses overlap");
    require(original.seconds == time && original.actors()[0].position == first.position
                && original.actors()[0].velocity == first.velocity,
            "worker refusal cannot mutate original observations");
    auto wall = makeObject(ObjectKind::box, {0, 0, flight ? 4.F : 1.5F});
    wall.transform[0] = 2;
    wall.transform[5] = 8;
    wall.transform[10] = flight ? 8.F : 3.F;
    scene.addObject(wall);
    require(job.continueBuild(scene, *snapshot), "submit geometry continuation");
    prepared = wait(job);
    if (!prepared.error.empty())
        std::cerr << "continuation flight=" << flight << " reverse=" << reverse << ' '
                  << prepared.error << '\n';
    require(prepared.runner && prepared.error.empty(), "edited geometry admits whole continuation");
    require(prepared.continuation && original.continuationCurrent(*prepared.continuation),
            "worker candidate carries its source read-set to final publication");
    const auto stale = *prepared.continuation;
    auto& resumed = *prepared.runner;
    require(resumed.current(scene) && resumed.seconds == time
                && resumed.report().startSeconds == time
                && resumed.timeline().frames().front().seconds == time,
            "new geometry epoch retains the simulation clock");
    for (std::size_t i = 0; i < scene.actors.size(); ++i) {
        const auto& before = original.actors()[i];
        const auto& after = resumed.actors()[i];
        require(after.position == before.position && after.velocity == before.velocity
                    && after.acceleration == before.acceleration
                    && after.targetIndex == before.targetIndex,
                "reconstruction cannot teleport or erase momentum");
    }
    for (int i = 0; i < 3000 && resumed.report().navigation() != RunVerdict::succeeded; ++i) {
        if (!resumed.step(scene))
            std::cerr << resumed.message << '\n';
        require(!resumed.report().failed(), "continuation keeps collision and physical checks");
    }
    require(resumed.report().navigation() == RunVerdict::succeeded,
            "edited group reaches its goals");
    require(!resumed.continuationCurrent(stale),
            "a worker source cannot be republished after execution");
    saveRunReport(scene,
                  resumed,
                  output
                      / (std::string("continuation-") + (flight ? "flight-" : "ground-")
                         + (reverse ? "reverse.json" : "forward.json")),
                  true);
}
} // namespace
namespace {
class SnapshotPreparer final : public IScenePreparer {
public:
    PreparedScene
    prepare(ScenePreparation request,
            const std::shared_ptr<const std::atomic_bool>& cancellation) const override {
        require(cancellation && !cancellation->load(), "preparer receives its task signal");
        PreparedScene result;
        result.revision = request.revision + 1;
        result.error = request.document.name;
        return result;
    }
};
void alternateContinuation(const Document& scene,
                           const Runner& original,
                           const RunnerContinuation& source) {
    SceneJob alternative(std::make_shared<SnapshotPreparer>());
    require(alternative.continueBuild(scene, source), "substitute continuation submission");
    auto prepared = wait(alternative);
    require(prepared.continuation && original.continuationCurrent(*prepared.continuation),
            "SceneJob attaches the original read-set even when a substitute omits it");
}
void preparationSubstitution() {
    SceneJob job(std::make_shared<SnapshotPreparer>());
    Document scene(InitialScene::empty);
    scene.name = "captured";
    scene.revision = 42;
    const auto captured = scene.snapshot();
    require(job.build(scene), "alternate preparer admitted");
    scene.name = "edited";
    ++scene.revision;
    const auto result = wait(job);
    require(result.revision == 42 && result.error == "captured" && !result.runner,
            "strategy consumes owned snapshot without publishing a runner");
    Document foreign(InitialScene::empty);
    foreign.revision = captured.revision;
    require(result.sourceCurrent(captured) && !result.sourceCurrent(scene)
                && !result.sourceCurrent(foreign),
            "SceneJob owns the captured source/version even when a substitute forges its revision");
}
} // namespace
int main(int argc, char** argv) {
    try {
        preparationSubstitution();
        require(argc == 2, "scene job output directory");
        const std::filesystem::path output = argv[1];
        std::filesystem::create_directories(output);
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                refusedActorScene(output, flight, reverse);
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                continueAfterEdit(output, reverse, flight);
        Document scene(InitialScene::empty);
        SceneJob job;
        require(job.build(scene), "submit real async Ground build");
        require(!job.build(scene), "one job at a time");
        ++scene.revision;
        auto result = wait(job);
        require(result.runner && result.error.empty() && !result.imported,
                "successful worker build");
        require(result.revision != scene.revision && !result.runner->current(scene),
                "edited scene must reject stale result");
        const auto path = output / "scene.json";
        saveDocument(scene, path);
        require(job.import(path, scene), "submit import");
        result = wait(job);
        require(result.sourceCurrent(scene) && result.runner && result.imported
                    && result.runner->reportCurrent(*result.imported),
                "import keeps the old origin receipt and the new destination report distinct");
        require(result.imported && result.runner && result.runner->current(*result.imported),
                "import prepares matching scene and runner");
        require(result.imported->revision == scene.revision + 1, "import uses new revision");
        require(job.import(output / "missing.json", scene), "missing file submitted");
        result = wait(job);
        require(!result.error.empty() && !result.runner && !result.imported,
                "failed import cannot replace live data");
        auto refused = scene.snapshot();
        refused.ground.maximumCellCount = 1;
        saveDocument(refused, output / "refused.json");
        require(job.import(output / "refused.json", scene),
                "submit valid scene with refused navigation");
        result = wait(job);
        require(result.imported && result.runner && !result.error.empty()
                    && result.runner->report().failed()
                    && result.runner->reportCurrent(*result.imported),
                "a valid terrain remains editable with its failed navigation report");
        require(job.build(scene), "retry after failure");
        require(wait(job).runner != nullptr, "retry succeeds");
        RunReport report;
        report.agents.resize(1);
        report.agents.front().navigation = RunVerdict::running;
        report.agents.front().failure =
            RunFailure{RunFailureKind::terrainCollision, "collision", 1, 0, {}, 0};
        require(report.navigation() == RunVerdict::failed,
                "body failures must not be reported as incomplete navigation");
        Runner runner;
        scene.actors.push_back({});
        scene.actors.front().start = {-8, 0, 0};
        scene.actors.front().goal = {8, 0, 0};
        ++scene.revision;
        require(runner.rebuild(scene), "fixed-step run rebuild");
        RunExecution execution(2);
        while (execution.advance(runner, scene)) {}
        const auto steps = runner.report().steps;
        require(steps == 2 && !execution.advance(runner, scene) && runner.report().steps == steps,
                "completed batch cannot advance beyond its budget");
        std::cout << "async import/build, isolation, stale revision, failure and retry passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
