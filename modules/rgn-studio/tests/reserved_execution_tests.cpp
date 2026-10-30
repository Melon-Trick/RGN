#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "assertions.h"
namespace {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
using Json = nlohmann::json;
Document fixture(const std::filesystem::path& input, float scale = 1, bool reverse = false) {
    auto d = loadDocument(input);
    d.ground.maximumInspectionCells = 0;
    d.inspection.capacity(2048);
    d.actors.assign(2, ActorDefinition{});
    d.actors[0].start = {-8 * scale, 0, 0};
    d.actors[0].goal = {8 * scale, 0, 0};
    d.actors[1].start = {0, -8 * scale, 0};
    d.actors[1].goal = {0, 8 * scale, 0};
    for (auto& a : d.actors) {
        a.profile.radius = .3F * scale;
        a.profile.height = .6F * scale;
        a.profile.maximumSpeed = 3 * scale;
        a.controller.waypointTolerance = a.controller.arrivalTolerance = .25F * scale;
        a.controller.lookAheadDistance = a.controller.slowdownDistance = 2 * scale;
        if (reverse)
            std::swap(a.start, a.goal);
    }
    if (reverse)
        std::reverse(d.actors.begin(), d.actors.end());
    d.reservationsEnabled = true;
    d.reservationAutomaticRecovery = false;
    d.avoidanceIntents.mode = AvoidanceIntentMode::reactiveOnly;
    d.reservationRecovery.delay().orders(2);
    d.reservedExecution.enabled = true;
    d.reservedExecution.maximumWorkspaceBytes = 1U << 20;
    return d;
}
void codecs(const std::filesystem::path& output) {
    Document d(InitialScene::empty);
    for (const auto bytes : {0U, 1U, 65536U}) {
        d.reservedExecution = {true, bytes, 2.5};
        const auto path = output / "codec.json";
        saveDocument(d, path);
        const auto copy = loadDocument(path);
        require(copy.reservedExecution.enabled
                    && copy.reservedExecution.maximumWorkspaceBytes == bytes
                    && copy.reservedExecution.maximumSeconds == 2.5
                    && d.snapshot().reservedExecution.maximumWorkspaceBytes == bytes,
                "reserved execution permission, limits and snapshot roundtrip");
    }
    auto old = documentJson(d);
    old["editor_schema"] = actorPublicationSceneSchemaVersion;
    old.erase("reserved_execution");
    const auto path = output / "legacy.json";
    std::ofstream(path) << old.dump();
    require(!loadDocument(path).reservedExecution.enabled,
            "old scene never silently opts into a stronger host contract");
    for (const auto& invalid : {Json(-1), Json(true), Json("seconds"), Json()}) {
        auto bad = documentJson(d);
        bad["reserved_execution"]["maximum_seconds"] = invalid;
        std::ofstream(path) << bad.dump();
        bool refused{};
        try {
            static_cast<void>(loadDocument(path));
        } catch (const std::exception&) {
            refused = true;
        }
        require(refused, "malformed lifetime cannot become an unlimited deadline");
    }
}
void executions(const std::filesystem::path& input, const std::filesystem::path& output) {
    std::size_t count{};
    for (const auto scale : {.5F, 1.F, 1.5F})
        for (const bool reverse : {false, true}) {
            auto d = fixture(input, scale, reverse);
            d.actors[reverse ? 0 : 1].body = BodyKind::box;
            Runner runner;
            if (!runner.rebuild(d) || runner.report().failed())
                throw std::runtime_error("reserved execution build: " + runner.message);
            const auto ready = runner.reservedExecutionAudit();
            require(ready.execution.active && ready.execution.members == 2
                        && ready.execution.controlled == 2 && ready.appliedFrames == 0
                        && ready.ledgerEnabled && ready.admittedBytes > 0,
                    "actual Runner captures the native owner and its admitted ledger");
            require(!runner.continuation(),
                    "exact execution cannot silently export a fresh controller/credit grant");
            const auto retained = ready.admittedBytes;
            for (std::size_t step = 0;
                 step < 3000 && runner.report().navigation() != RunVerdict::succeeded;
                 ++step) {
                if (!runner.step(d)) {
                    saveRunReport(d, runner, output / "failed.json", true);
                    throw std::runtime_error("reserved execution step: " + runner.message);
                }
                const auto audit = runner.reservedExecutionAudit();
                require(audit.execution.steps == runner.report().steps
                            && audit.appliedFrames == runner.report().steps
                            && audit.execution.nextSeconds == runner.seconds
                            && audit.admittedBytes == retained,
                        "Runner acknowledges each exact-clock physical frame once");
            }
            require(runner.report().navigation() == RunVerdict::succeeded
                        && !runner.report().failed() && runner.minimumSeparation >= 0,
                    "both mixed bodies arrive without losing collision/quality checks");
            for (const auto& a : runner.actors())
                require(a.arrived && a.parked && a.executionProgress && a.velocity == Vec3{}
                            && a.acceleration == Vec3{},
                        "real native rested completion and progress reach the public actors");
            const auto legs = runner.actors().front().completedLegs;
            require(runner.step(d) && runner.actors().front().completedLegs == legs
                        && runner.reservedExecutionAudit().execution.active,
                    "a parked frame preserves exact observations without counting arrival twice");
            const auto path = output / ("execution-" + std::to_string(count++) + ".json");
            saveRunReport(d, runner, path, true);
            std::ifstream stream(path);
            const auto report = Json::parse(stream);
            const auto& execution = report.at("reserved_execution");
            require(execution.at("enabled") == true && execution.at("retained") == true
                        && execution.at("applied_frames") == runner.report().steps
                        && execution.at("authorized_frames") == runner.report().steps,
                    "reports describe actual native authorization and application");
        }
    std::cout << "reserved_runner_replays=" << count << '\n';
}
void volumeAndIdle(const std::filesystem::path& input, const std::filesystem::path& output) {
    auto d = fixture(input);
    for (auto& a : d.actors) {
        a.navigationDomain = navigation_domains::volume;
        a.profile.domains = NavigationDomainSet{navigation_domains::volume};
        a.start.z = a.goal.z = 3;
    }
    ActorDefinition idle;
    idle.behavior.kind = BehaviorKind::idle;
    idle.start = {12, 12, 0};
    d.actors.push_back(idle);
    ActorDefinition disabled;
    disabled.enabled = false;
    d.actors.push_back(disabled);
    Runner runner;
    if (!runner.rebuild(d) || runner.report().failed())
        throw std::runtime_error("volume/idle build: " + runner.message);
    const auto original = runner.actors()[2].observedMovement();
    for (std::size_t step = 0;
         step < 3000 && (!runner.actors()[0].arrived || !runner.actors()[1].arrived);
         ++step)
        if (!runner.step(d))
            throw std::runtime_error("volume/idle step: " + runner.message);
    const auto audit = runner.reservedExecutionAudit();
    require(
        runner.actors()[0].arrived && runner.actors()[1].arrived && !runner.report().failed()
            && audit.execution.members == 3 && audit.execution.controlled == 2
            && motion_detail::identicalMovementState(original,
                                                     runner.actors()[2].observedMovement())
            && !runner.actors()[2].executionProgress,
        "Volume routes share the same executor with a fixed body and an excluded disabled actor");
    saveRunReport(d, runner, output / "volume-idle.json", true);
}
void refusals(const std::filesystem::path& input) {
    {
        auto d = fixture(input);
        d.reservationAutomaticRecovery = true;
        Runner runner;
        require(!runner.rebuild(d)
                    && runner.reservedExecutionAudit().execution.status
                           == MovementContinuationStatus::unsupportedCapability,
                "incompatible automatic recovery is explicitly refused");
    }
    {
        auto d = fixture(input);
        d.reservedExecution.maximumWorkspaceBytes = 1;
        Runner runner;
        require(!runner.rebuild(d)
                    && runner.reservedExecutionAudit().execution.status
                           == MovementContinuationStatus::budgetExceeded,
                "native/host capture does not bypass the user's retained budget");
    }
    for (const bool hostRefusal : {false, true}) {
        auto d = fixture(input);
        if (hostRefusal)
            d.publicationWorkspaceBytes = 1;
        Runner runner;
        require(runner.rebuild(d), "revocation fixture ready");
        const auto before = runner.actors().front().observedMovement();
        if (!hostRefusal)
            runner.revokeReservedExecution();
        require(!runner.step(d) && runner.seconds == 0
                    && motion_detail::identicalMovementState(
                        before, runner.actors().front().observedMovement())
                    && !runner.reservedExecutionAudit().execution.active
                    && runner.reservedExecutionAudit().appliedFrames == 0,
                "revocation/publication refusal never applies or fakes a physical frame");
        require(runner.reservedExecutionAudit().execution.steps == (hostRefusal ? 1U : 0U),
                "authorized but refused host frames stay distinguishable");
    }
}
void poseAuthorities() {
    for (const auto scale : {.5F, 1.F, 2.F})
        for (const float sign : {-1.F, 1.F})
            for (const auto body : {BodyKind::capsule, BodyKind::box}) {
                Document d(InitialScene::empty);
                d.addBox({0, 0, 2 * scale}, {.02F * scale, 8 * scale, 4 * scale});
                BodyAudit audit(d.triangles);
                ActorDefinition definition;
                definition.body = body;
                definition.profile.radius = .2F * scale;
                definition.profile.height = .4F * scale;
                ActorState actor;
                actor.position = Vec3{-3 * sign, 0, .2F} * scale;
                actor.actionPosition = Vec3{-2 * sign, 0, .2F} * scale;
                actor.proposedMotion = MovementState{Vec3{3 * sign, 0, .2F} * scale};
                LocalAvoidanceSystem solver;
                actor.avoidanceId = *solver.addAgent(actor.position);
                require(!audit.terrain(definition, actor.position, *actor.actionPosition),
                        "positional fallback alone would miss the wall");
                const auto pose = observeActorPose(actor, solver, solver, Runner::timeStep);
                require(pose && audit.terrain(definition, actor.position, pose->position),
                        "complete authored pose is the actual swept collision candidate");
            }
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "scene and report output required");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        codecs(output);
        poseAuthorities();
        executions(argv[1], output);
        volumeAndIdle(argv[1], output);
        refusals(argv[1]);
        std::cout << "reserved_runner_refusal_categories=4 body_pose_variants=12\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
