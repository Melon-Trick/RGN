#include <rgn/motion/control/movement_controller.h>

#include <array>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <ostream>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>
#include <rgn_editor/timeline/run_timeline.h>

#include "action_contracts.h"
#include "assertions.h"
#include "capability_contracts.h"
#include "rgn/planning/coordination/navigation_formation.h"
#include "start_contracts.h"

using editor_tests::require;
using namespace rgn_editor;
namespace {
void geometryContracts() {
    Document document(InitialScene::empty);
    document.addBox({0, 0, 2}, {.02F, 8, 4});
    BodyAudit audit(document.triangles);
    ActorDefinition actor;
    for (const auto body : {BodyKind::capsule, BodyKind::box}) {
        actor.body = body;
        require(!audit.terrain(actor, {-3, 0, .2F}, {-3, 0, .2F}), "clear initial body");
        require(!audit.terrain(actor, {3, 0, .2F}, {3, 0, .2F}), "clear final body");
        for (int direction = 0; direction < 2; ++direction) {
            const float sign = direction == 0 ? 1.F : -1.F;
            const auto hit = audit.terrain(actor, {-3 * sign, 0, .2F}, {3 * sign, 0, .2F});
            require(
                hit && hit->fraction > 0 && hit->fraction < 1,
                "thin obstacle crossed between two clear endpoints must fail in both directions");
        }
        require(audit.terrain(actor, {0, 0, .2F}, {0, 0, .2F}).has_value(),
                "embedded body must fail");
        require(!audit.terrain(actor, {-3, 0, 0}, {-3, 2, 0}),
                "tangential ground contact is valid");
        require(
            BodyAudit::actors(actor, {-3, 0, .2F}, {3, 0, .2F}, actor, {3, 0, .2F}, {-3, 0, .2F})
                .has_value(),
            "relative sweep must detect actors exchanging positions");
        require(
            !BodyAudit::actors(actor, {-3, 0, .2F}, {-2, 0, .2F}, actor, {3, 0, .2F}, {4, 0, .2F}),
            "parallel separated actors");
    }
}
void timelineContracts() {
    RunTimeline timeline;
    ActorState actor;
    actor.routeRevision = 1;
    for (std::size_t step = 0; step <= RunTimeline::maximumFrames; ++step) {
        actor.position.x = static_cast<float>(step);
        timeline.record(std::span(&actor, 1), step, static_cast<double>(step) / 60);
    }
    require(timeline.frames().size() == RunTimeline::maximumFrames && timeline.truncated()
                && timeline.frames().front().step == 1
                && timeline.bytes() <= RunTimeline::maximumBytes,
            "timeline must evict old frames within its storage limits");
    require(timeline.frames().front().actors.front().route
                == timeline.frames().back().actors.front().route,
            "unchanged routes must share one snapshot");
    const auto previous = timeline.frames().back().actors.front().route;
    ++actor.routeRevision;
    actor.route.message = "next leg";
    timeline.record(std::span(&actor, 1), 18002, 300.1);
    require(timeline.frames().back().actors.front().route != previous
                && previous->result.message.empty(),
            "new leg must preserve the old route for seeking");
    timeline.clear();
    require(timeline.frames().empty() && !timeline.truncated(),
            "reset must discard the old timeline");
}
void recordMovement(std::ostream& trace, const Runner& runner, const rgn::MovementState& previous) {
    const auto& observed = runner.actors().front();
    const auto& command = observed.movement;
    trace << runner.report().steps << ',' << runner.seconds << ',' << observed.position.x << ','
          << observed.position.y << ',' << observed.position.z << ',' << observed.velocity.length()
          << ',' << observed.acceleration.length() << ','
          << (observed.acceleration - previous.acceleration).length() / Runner::timeStep << ','
          << observed.preferred.length() << ',' << command.desiredSpeed << ','
          << command.remainingDistance << ',' << command.target.x << ',' << command.target.y << ','
          << command.target.z << ',' << command.pathPointIndex << ','
          << (observed.position - previous.position).length() << ',' << command.reachedPathEnd
          << ',' << observed.arrived << ',' << command.desiredVelocity.x << ','
          << command.desiredVelocity.y << ',' << command.desiredVelocity.z << ','
          << observed.preferred.x << ',' << observed.preferred.y << ',' << observed.preferred.z
          << ',' << observed.velocity.x << ',' << observed.velocity.y << ',' << observed.velocity.z
          << ',' << observed.acceleration.x << ',' << observed.acceleration.y << ','
          << observed.acceleration.z << '\n';
}
std::ofstream movementTrace(const std::filesystem::path& path, bool enabled) {
    std::ofstream samples;
    if (enabled) {
        samples.exceptions(std::ios::badbit | std::ios::failbit);
        samples.open(path);
        samples << std::setprecision(std::numeric_limits<double>::max_digits10)
                << "step,seconds,x,y,z,speed,acceleration,jerk,preferred,command_speed,"
                   "remaining,target_x,target_y,target_z,path_point,chord,command_end,arrived,"
                   "command_vx,command_vy,command_vz,preferred_vx,preferred_vy,preferred_vz,"
                   "vx,vy,vz,ax,ay,az\n";
    }
    return samples;
}
void finish(Runner& runner,
            const Document& document,
            std::size_t maximumSteps = 1800,
            bool recover = false,
            bool braking = false,
            std::ostream* trace = nullptr) {
    bool resumed = false;
    for (std::size_t step = 0; step < maximumSteps && !runner.report().failed()
                               && runner.report().navigation() == RunVerdict::running;
         ++step) {
        if (recover && step == 10) {
            runner.requestReservationRecovery(braking);
        }
        if (braking && step > 10 && !resumed && runner.reservationRecoveryBraking
            && runner.actors().front().velocity == Vec3{}
            && runner.actors().front().acceleration == Vec3{}) {
            runner.requestReservationRecovery();
            resumed = true;
        }
        const auto previous = runner.actors().front().observedMovement();
        const bool previouslyArrived = runner.actors().front().arrived;
        if (!runner.step(document))
            break;
        const auto& observed = runner.actors().front();
        if (trace)
            recordMovement(*trace, runner, previous);
        if (!previouslyArrived && observed.arrived && !observed.model && !observed.actions
            && !observed.reservation) {
            require(previous.velocity == Vec3{} && observed.velocity == Vec3{}
                        && observed.acceleration == Vec3{}
                        && observed.position == previous.position,
                    "terminal arrival must preserve the last actual motion and certify exact rest");
            require((observed.acceleration - previous.acceleration).length() / Runner::timeStep
                        <= observed.controller.agent().maximumJerk,
                    "terminal arrival must certify the final acceleration release against jerk");
        }
        if (braking && resumed && runner.reservationRecoverySuccesses == 2) {
            const auto& points = runner.actors().front().reservedPoints;
            if (points.size() >= 2)
                maximumSteps =
                    static_cast<std::size_t>(std::ceil(points[points.size() - 2].seconds
                                                       / static_cast<double>(Runner::timeStep)))
                    + 1;
        }
    }
    runner.finishReport();
}
struct RouteRunOptions {
    std::size_t maximumSteps;
    bool recover, braking, trace;
};
void finishRoute(Runner& runner,
                 const Document& document,
                 const RouteRunOptions& options,
                 const std::filesystem::path& path) {
    auto samples = movementTrace(path, options.trace);
    finish(runner,
           document,
           options.maximumSteps,
           options.recover,
           options.braking,
           samples.is_open() ? &samples : nullptr);
}
bool reservationMode(std::string_view mode) {
    return !mode.empty() && mode != "traffic" && mode != "trace";
}
void runnerContracts(const std::filesystem::path& output) {
    Document document(InitialScene::empty);
    Runner runner;
    require(runner.rebuild(document) && runner.report().navigation() == RunVerdict::empty,
            "empty scene cannot claim a successful test");
    document.actors.push_back({});
    auto& actor = document.actors.front();
    actor.start = {-12, 0, 0};
    actor.goal = {12, 0, 0};
    ++document.revision;
    for (const auto body : {BodyKind::capsule, BodyKind::box}) {
        actor.body = body;
        for (int direction = 0; direction < 2; ++direction) {
            require(runner.rebuild(document), "flat report build");
            runner.finishReport();
            require(runner.report().navigation() == RunVerdict::incomplete,
                    "zero steps must remain incomplete");
            require(runner.step(document), "resume incomplete run");
            finish(runner, document);
            if (runner.report().failed())
                std::cerr << runner.report().agents.front().failure->explanation << '\n';
            require(!runner.report().failed()
                        && runner.report().navigation() == RunVerdict::succeeded,
                    "flat arrival requires completed navigation and no body collision");
            std::swap(actor.start, actor.goal);
            ++document.revision;
        }
    }
    require(runner.rebuild(document), "export build");
    finish(runner, document);
    const auto path = output / std::filesystem::path(u8"rapport-réussi-场景.json");
    saveRunReport(document, runner, path);
    std::ifstream input(path);
    const auto json = nlohmann::json::parse(input);
    require(json.at("navigation") == "succeeded" && json.at("verdict") == "unverified"
                && json.at("physics") == "not_simulated"
                && json.at("scene").at("editor_schema") == editorSceneSchemaVersion,
            "a geometrical pass must never certify physics; retain replayable source scene");
    const auto& effective = json.at("agents").at(0).at("effective_query");
    require(
        effective.at("traversal").at("agentRadius")
                == bodyClearanceRadius(actor.body, actor.profile.radius, actor.profile.height, true)
            && effective.at("trajectory").at("maximumSpeed") == actor.profile.maximumSpeed
            && effective.contains("kinematic") && effective.contains("hierarchy"),
        "report records the complete policy after body and motion overrides");
    const auto replay = loadDocument(path);
    require(replay.triangles.size() == document.triangles.size()
                && replay.actors.front().goal == document.actors.front().goal,
            "report must import as a replayable scene without a separate companion file");
    saveDocument(document, output / "flat.json");
    document.sculpt({}, 8, 3);
    actor.body = BodyKind::capsule;
    require(runner.rebuild(document), "sculpted report build");
    finish(runner, document);
    std::cout << "Hill navigation=" << verdictName(runner.report().navigation())
              << " failure=" << runner.report().failed() << '\n';
    saveRunReport(document, runner, output / "hill-report.json");
    saveDocument(document, output / "hill.json");
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed(),
            "sculpted hill route must complete without body collision");
    std::swap(actor.start, actor.goal);
    ++document.revision;
    require(runner.rebuild(document), "reverse hill build");
    finish(runner, document);
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed(),
            "reverse sculpted hill route must complete without body collision");
    saveRunReport(document, runner, output / "hill-reverse-report.json");
    // An oversized body on the same route clips the hill independently of the foot corridor.
    ActorDefinition probe = actor;
    probe.profile.radius = 2;
    probe.profile.height = 4;
    BodyAudit audit(document.triangles);
    require(audit.terrain(probe, {0, 0, 1}, {0, 0, 1}).has_value(), "hill body penetration");
    auto embedded = document;
    probe.start = {0, 0, 1};
    probe.behavior.kind = BehaviorKind::idle;
    embedded.actors = {probe};
    Runner embeddedRunner;
    require(embeddedRunner.rebuild(embedded) && embeddedRunner.report().agents.front().failure
                && embeddedRunner.report().agents.front().failure->code.name()
                       == "terrain_collision",
            "embedded hill body must produce a terrain collision report");
    const auto firstFailure = embeddedRunner.report().agents.front().failure->step;
    require(!embeddedRunner.step(embedded)
                && embeddedRunner.report().agents.front().failure->step == firstFailure,
            "refused playback must preserve the first collision failure");
    saveRunReport(embedded, embeddedRunner, output / "hill-embedded-report.json");
    require(embedded.undo() && embeddedRunner.rebuild(embedded)
                && !embeddedRunner.report().failed(),
            "removing the hill clears the actual retained collision");
    require(document.undo(), "undo sculpture");
    require(runner.rebuild(document) && !runner.report().failed(),
            "rebuild clears retained failures");
    actor.goal = {1000, 1000, 0};
    ++document.revision;
    require(runner.rebuild(document) && runner.report().failed(), "unreachable goal must fail");
    require(runner.report().agents.front().failure->code.name() == "route_unavailable",
            "route failure reason");
    saveRunReport(document, runner, output / "unreachable-report.json");
    ++document.revision;
    bool refused = false;
    try {
        saveRunReport(document, runner, output / "stale.json");
    } catch (const std::exception&) {
        refused = true;
    }
    require(refused, "stale world cannot be paired with old evidence");
}
void corpusContracts(const std::filesystem::path& corpus,
                     const std::filesystem::path& output,
                     std::string_view mode) {
    const bool traffic = mode == "traffic";
    const bool groupTraffic = mode == "reserved-traffic";
    const bool formation = mode == "formation";
    const bool trace = mode == "trace";
    const bool reservations = reservationMode(mode);
    const bool replan = mode == "replan";
    const bool recover =
        reservations && mode != "reservations" && !replan && !formation && !groupTraffic;
    const bool braking = mode == "braking" || mode == "temporal";
    auto document = loadDocument(corpus);
    Runner runner;
    require(runner.rebuild(document), "external initial build");
    std::vector<Vec3> centers;
    for (const auto& polygon : runner.groundDebug().polygons) {
        Vec3 center{};
        for (std::size_t i = 0; i < polygon.vertexCount; ++i)
            center += polygon.vertices[i];
        centers.push_back(center / static_cast<float>(polygon.vertexCount));
    }
    require(!centers.empty(), "external regions required");
    document.reservationsEnabled = reservations;
    if (traffic) {
        document.trafficEnabled = true;
        document.actors.front().traffic.automatic().interval(2).cooldown(5).gain(.5, .1);
    }
    if (groupTraffic) {
        document.trafficEnabled = true;
        document.groupTraffic.automatic().interval(10000).gain(100000, 1).prediction(
            Runner::timeStep, document.reservationRecovery.maximumSteps);
    }
    document.reservationRecovery.delay(mode == "temporal");
    // Reproducible external corpus selection.
    // NOLINTNEXTLINE(bugprone-random-generator-seed)
    std::mt19937 random(42);
    std::size_t executed{};
    std::size_t succeeded{};
    bool terminalCurvatureValid = true;
    for (int pair = 0; pair < 8; ++pair) {
        auto start = centers[random() % centers.size()];
        auto goal = centers[random() % centers.size()];
        for (int phase = 0; phase < 2; ++phase) {
            if (phase == 1)
                document.addBox((start + goal) * .5F + Vec3{0, 0, 1}, {2, 2, 2});
            for (int direction = 0; direction < 2; ++direction) {
                document.actors.front().start = start;
                document.actors.front().goal = goal;
                document.formation.enabled = false;
                ++document.revision;
                require(runner.rebuild(document), "Recast corpus report build");
                if (formation && !runner.report().failed()) {
                    // Corpus endpoints are polygon centers, sometimes above the detailed
                    // floor. Give the formation the already projected physical destination.
                    const auto target = runner.actors().front().route.path.points.back().position;
                    document.formation.enabled = true;
                    document.formation.settings.layout(rgn::NavigationFormationShape::custom);
                    document.formation.slots = {{77, target, 1}};
                    ++document.revision;
                    require(runner.rebuild(document) && !runner.report().failed()
                                && runner.formationResult.assignments.size() == 1
                                && runner.formationResult.assignments.front().slot == 77,
                            "external formation preserves every feasible reserved route");
                }
                executed += runner.actors().front().runnable ? 1 : 0;
                auto maximumSteps = std::size_t{1800};
                const auto& reserved = runner.actors().front().reservedPoints;
                if (reservations && runner.actors().front().runnable && reserved.size() >= 2)
                    maximumSteps =
                        static_cast<std::size_t>(std::ceil(reserved[reserved.size() - 2].seconds
                                                           / static_cast<double>(Runner::timeStep)))
                        + 1;
                if (replan && !runner.report().failed() && maximumSteps > 10) {
                    for (int step = 0;
                         step < 10 && runner.report().navigation() == RunVerdict::running;
                         ++step)
                        require(runner.step(document), "external replan approach");
                    const auto continuation = runner.continuation();
                    require(continuation.has_value(), "external observed continuation");
                    const auto observed = runner.actors().front().observedMovement();
                    Runner candidate;
                    require(candidate.rebuild(document, &*continuation)
                                && !candidate.report().failed(),
                            "external continuation from moving pose must remain feasible");
                    const auto actual = candidate.actors().front().observedMovement();
                    require(actual.position == observed.position
                                && actual.velocity == observed.velocity
                                && actual.acceleration == observed.acceleration,
                            "external continuation preserves observations");
                    runner = std::move(candidate);
                    const auto& points = runner.actors().front().reservedPoints;
                    maximumSteps = static_cast<std::size_t>(std::ceil(
                                       (points[points.size() - 2].seconds - runner.seconds)
                                       / static_cast<double>(Runner::timeStep)))
                                   + 2;
                }
                const auto name = "recast-" + std::to_string(pair) + "-" + std::to_string(phase)
                                  + "-" + std::to_string(direction);
                finishRoute(runner,
                            document,
                            {maximumSteps, recover, braking, trace},
                            output / (name + ".csv"));
                if (recover && runner.actors().front().runnable && maximumSteps > 10) {
                    require(runner.reservationRecoverySuccesses == (braking ? 2U : 1U),
                            "external moving path must recover its allocation");
                    require(runner.report().navigation() == RunVerdict::succeeded,
                            "every recovered external path must arrive");
                }
                if (groupTraffic && runner.actors().front().runnable) {
                    require(runner.actors().front().trafficChecks > 0,
                            "external reserved route exercises collective arbitration");
                    require(runner.actors().front().trafficSwitches == 0,
                            "external high gain threshold preserves the original certified route");
                }
                succeeded += runner.report().navigation() == RunVerdict::succeeded ? 1 : 0;
                saveRunReport(document, runner, output / (name + ".json"));
                require(runner.report().agents.front().bodyChecks > 0,
                        "external geometry must be checked");
                std::cout << name << " navigation=" << verdictName(runner.report().navigation())
                          << " failed=" << runner.report().failed() << '\n';
                // Retain the failure verdict, but collect the whole independent
                // matrix before reporting it. The deadline/assertion is unchanged.
                if (pair == 1 && direction == 0)
                    terminalCurvatureValid &= runner.report().navigation() == RunVerdict::succeeded;
                std::swap(start, goal);
            }
            if (phase == 1)
                require(document.undo(), "external edit undo");
        }
    }
    require(terminalCurvatureValid,
            "terminal curvature must not invalidate the Recast arrival command");
    require(executed > 0, "external cases must exercise executable native plans");
    require(succeeded >= 22, "external corpus must preserve its 22 successful arrivals");
    std::cout << "External executable plans=" << executed << "/32\n";
}
} // namespace
int main(int argc, char* argv[]) {
    try {
        require(argc == 3 || argc == 4, "expected external OBJ and output directory");
        const std::filesystem::path output = argv[2];
        std::filesystem::create_directories(output);
        const auto mode = argc == 4 ? std::string_view(argv[3]) : std::string_view{};
        if (mode != "trace") {
            geometryContracts();
            editor_tests::startContracts(output);
            editor_tests::capabilityContracts(output);
            editor_tests::actionContracts(output);
            timelineContracts();
            runnerContracts(output);
        }
        corpusContracts(argv[1], output, mode);
        std::cout << "Run report contracts passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
