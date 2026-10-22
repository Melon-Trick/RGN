#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/coordination/cohorts/braking_cohort.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/scene_io.h>

#include "assertions.h"
#include "braking_hold_contract.h"
#include "rested_handoff_contract.h"
#include "stationary_guidance_fixture.h"

namespace {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
using Status = MovementPreparationStatus;
constexpr float dt = .03125F;
QueryControl controlled(const std::shared_ptr<RetainedMemoryBudget>& budget) {
    QueryControl control;
    control.memoryBudget = budget;
    return control;
}
void configure(stationary_guidance_test::Fixture& f, float scale, bool rotated) {
    f.document.reservationRecovery.maximumSteps = 2048;
    f.document.reservationRecovery.goalHoldSeconds = .5;
    f.document.reservationRecovery.trackingMargin = .025F * scale;
    auto& actor = f.actors[f.mover];
    actor.velocity = rotated ? Vec3{0, .5F * scale, 0} : Vec3{.5F * scale, 0, 0};
    actor.acceleration = rotated ? Vec3{0, .25F * scale, 0} : Vec3{.25F * scale, 0, 0};
}
class Volume final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 81, 1};
    }
    bool contains(Vec3 p) const override {
        return p.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return contains(a) && contains(b) && radius >= 0;
    }
};
void volumeSources(stationary_guidance_test::Fixture& f) {
    auto support = std::make_shared<Volume>();
    for (std::size_t i = 0; i < f.actors.size(); ++i) {
        auto& actor = f.actors[i];
        auto& definition = f.document.actors[i];
        actor.position.z = actor.position.x * .5F;
        actor.velocity.z = actor.velocity.x * .5F;
        actor.acceleration.z = actor.acceleration.x * .5F;
        actor.targets.front().z = actor.targets.front().x * .5F;
        actor.arrivalSubset->position = actor.targets.front();
        definition.profile.domains = {navigation_domains::volume};
        actor.controller = MovementController(definition.profile, definition.controller);
        Path path;
        path.points = {{actor.position}, {actor.targets.front()}};
        require(actor.controller.setMotionPlan(MotionPlan::buildConstrained(
                    std::move(path), support, 0, definition.controller.motionPlan)),
                "Volume source plan");
        actor.groundProvider.reset();
    }
}
void playback(bool volume = false) {
    std::size_t variants{};
    for (const float scale : {.5F, 1.F, 2.F})
        for (bool rotated : {false, true})
            for (bool reversed : {false, true})
                for (const auto body : {BodyKind::capsule, BodyKind::box}) {
                    stationary_guidance_test::Fixture f(scale,
                                                        rotated,
                                                        reversed,
                                                        reversed ? SmoothingMode::cubicHermite
                                                                 : SmoothingMode::linear,
                                                        body);
                    configure(f, scale, rotated);
                    if (volume)
                        volumeSources(f);
                    auto& actor = f.actors[f.mover];
                    const auto initial = actor.physicalMovementObservation();
                    const auto fixed = f.actors[f.fixed].physicalMovementObservation();
                    const auto goal = actor.targets.front();
                    const auto revision = actor.routeRevision;
                    const auto plan = actor.controller.motionPlan()->sharedPath();
                    auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
                    {
                        auto transaction = prepareInitialBrakingActorCohort(
                            f.document, f.actors, 0, dt, controlled(budget));
                        require(transaction.info().status == Status::success
                                    && transaction.info().members == 1,
                                "private physical brake admitted");
                        require(!actor.reservation && !actor.controller.isBraking()
                                    && actor.routeRevision == revision
                                    && motion_detail::identicalMovementState(
                                        initial, actor.physicalMovementObservation()),
                                "preparation cannot publish or erase momentum");
                        auto installed = transaction.publish(f.document, f.actors, 0);
                        require(
                            installed && actor.controller.isBraking() && actor.reservation
                                && actor.routeRevision == revision + 1
                                && actor.targets.front() == goal
                                && actor.controller.motionPlan()->sharedPath() == plan
                                && !actor.arrived && !actor.parked && !actor.stationaryGuided
                                && motion_detail::identicalMovementState(
                                    initial, actor.physicalMovementObservation()),
                            "complete authority published without physical or arrival mutation");
                        require(!transaction.publish(f.document, f.actors, 0),
                                "one publication only");
                        LocalAvoidanceSystem solver;
                        std::array<ActorMotionPublication, 2> staging;
                        for (auto& member : f.actors)
                            member.avoidanceId =
                                *solver.addAgent(member.position + member.avoidanceOffset);
                        double now{};
                        const auto frames = static_cast<std::size_t>(
                            std::ceil((transaction.info().endSeconds + 1) / dt));
                        for (std::size_t frame = 0; frame < frames; ++frame) {
                            const auto next = installed.execution->advance(f.actors, now);
                            require(next.status == MovementContinuationStatus::success,
                                    "native brake and renewed hold authorize complete frames");
                            require(
                                publishActorMotionFrame(f.actors, staging, solver, solver, dt, 4096)
                                        .status
                                    == ActorPublicationStatus::success,
                                "full native observation published");
                            installed.execution->applied(f.actors);
                            now = next.nextSeconds;
                            require(motion_detail::identicalMovementState(
                                        fixed, f.actors[f.fixed].physicalMovementObservation()),
                                    "fixed full state remains unchanged");
                        }
                        require(actor.velocity == Vec3{} && actor.acceleration == Vec3{}
                                    && actor.position != initial.position && !actor.arrived
                                    && !actor.parked && actor.targets.front() == goal
                                    && actor.reservedPoints.size() == 2
                                    && actor.reservedPoints.back().seconds > now
                                    && installed.table->info().agents == 2,
                                "real stop remains occupied beyond original horizon without "
                                "inventing arrival");
                    }
                    // Live actor leases intentionally survive the transaction and executor.
                    f.actors.clear();
                    require(budget->used() == 0,
                            "all retained admissions released with their owners");
                    ++variants;
                }
    std::cout << "physical-stop domain=" << (volume ? "Volume" : "Ground")
              << " variants=" << variants << '\n';
}
void refusals() {
    for (unsigned kind = 0; kind < 20; ++kind) {
        stationary_guidance_test::Fixture f;
        configure(f, 1, false);
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        auto budget = std::make_shared<RetainedMemoryBudget>(kind == 0 ? 1 : 1U << 22);
        auto control = controlled(budget);
        control.cancellationFlag = cancelled;
        if (kind == 1)
            f.document.reservationRecovery.maximumSteps = 1;
        if (kind == 2)
            f.document.reservationRecovery.maximumPoints = 2;
        if (kind == 3)
            f.document.reservationRecovery.maximumAgents = 1;
        if (kind == 4)
            *cancelled = true;
        if (kind == 5)
            control.deadline = std::chrono::steady_clock::now();
        if (kind == 6)
            f.ground->allowed = false;
        if (kind == 7)
            f.ground->callback = [&] { ++f.actors[f.mover].routeRevision; };
        if (kind == 8)
            f.ground->callback = [&] { *cancelled = true; };
        if (kind == 9)
            f.actors[f.fixed].position = f.actors[f.mover].position;
        if (kind == 10)
            f.actors[f.fixed].velocity.x = .5F;
        if (kind == 11)
            f.document.actors[f.mover].behavior.kind = BehaviorKind::loop;
        const auto initial = f.actors[f.mover].physicalMovementObservation();
        {
            auto transaction =
                prepareInitialBrakingActorCohort(f.document, f.actors, 0, dt, control);
            if (kind == 12)
                ++f.ground->revision;
            if (kind == 13)
                f.document.reservationRecovery.trackingMargin *= 2;
            if (kind == 14)
                ++f.document.revision;
            if (kind == 15)
                ++f.actors[f.mover].routeRevision;
            if (kind == 16)
                f.actors[f.mover].targets.front().x += 1;
            if (kind == 17)
                f.document.actors[f.fixed].profile.radius *= 2;
            if (kind == 18)
                *cancelled = true;
            if (kind == 19)
                f.document.reservationRecovery.maximumSteps /= 2;
            const auto result = transaction.publish(f.document, f.actors, 0);
            require(!result && !transaction.info().published && !f.actors[f.mover].reservation
                        && !f.actors[f.fixed].reservation
                        && !f.actors[f.mover].controller.isBraking()
                        && motion_detail::identicalMovementState(
                            initial, f.actors[f.mover].physicalMovementObservation()),
                    "capability, capacity, interruption, collision or late mutation cannot publish "
                    "a prefix");
        }
        require(budget->used() == 0, "refused transaction releases ledger completely");
    }
    std::cout << "refusals=20\n";
}
void publicationCallbacks() {
    for (bool exception : {false, true}) {
        stationary_guidance_test::Fixture f;
        configure(f, 1, false);
        auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
        auto transaction =
            prepareInitialBrakingActorCohort(f.document, f.actors, 0, dt, controlled(budget));
        require(transaction.info().status == Status::success, "callback transaction prepared");
        bool called{};
        f.ground->onStamp = [&] {
            called = true;
            require(!transaction.publish(f.document, f.actors, 0),
                    "reentrant publication is refused");
            if (exception)
                throw std::runtime_error("foreign source failure");
        };
        if (exception) {
            bool propagated{};
            try {
                static_cast<void>(transaction.publish(f.document, f.actors, 0));
            } catch (const std::runtime_error&) {
                propagated = true;
            }
            require(called && propagated && !f.actors[f.mover].reservation,
                    "foreign exception propagates without publication or stranded busy guard");
            f.ground->onStamp = {};
        }
        require(transaction.publish(f.document, f.actors, 0) && called,
                "outer publication or explicit retry after exception remains valid");
        f.ground->onStamp = {};
    }
    std::cout << "reentrant/exception publication=2\n";
}
class ObservedReclamationBudget final : public RetainedMemoryBudget {
public:
    using RetainedMemoryBudget::RetainedMemoryBudget;
    mutable std::size_t calls{};

protected:
    bool reclaim(std::size_t) const override {
        ++calls;
        return false;
    }
};
void runnerConsumer(const char* scene) {
    auto document = loadDocument(scene);
    document.ground.maximumInspectionCells = 0;
    document.inspection.capacity(2048);
    document.actors.assign(2, ActorDefinition{});
    document.actors[0].start = {-4, -2, 0};
    document.actors[0].goal = {4, -2, 0};
    document.actors[1].start = {-4, 2, 0};
    document.actors[1].goal = {4, 2, 0};
    document.reservationRecovery.maximumSteps = 2048;
    document.reservationRecovery.goalHoldSeconds = .5;
    for (auto mode : {AvoidanceIntentMode::reactiveOnly, AvoidanceIntentMode::certifiedRecovery}) {
        document.avoidanceIntents.mode = mode;
        Runner runner;
        require(runner.rebuild(document) && !runner.initialBraking.requested,
                "rebuild never invokes explicit braking");
        for (unsigned i = 0; i < 20; ++i)
            require(runner.step(document), "ordinary real Ground frame");
        const auto before = runner.actors()[0].physicalMovementObservation();
        require(before.velocity != Vec3{} && before.acceleration != Vec3{},
                "real moving input has momentum");
        const auto clock = runner.seconds;
        auto denied = std::make_shared<ObservedReclamationBudget>(1);
        const auto deniedInfo = runner.prepareInitialBrakingCohort(document, controlled(denied));
        require(denied->calls == 0 && deniedInfo.status == Status::budgetExceeded
                    && !deniedInfo.published && denied->used() == 0 && runner.seconds == clock
                    && motion_detail::identicalMovementState(
                        before, runner.actors()[0].physicalMovementObservation()),
                "Atomic allocation refuses without foreign reclamation or physical change; next "
                "call releases busy "
                "guard");
        auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
        const auto info = runner.prepareInitialBrakingCohort(document, controlled(budget));
        require(info.published && info.members == 2 && runner.reservedExecutionAudit().retained
                    && motion_detail::identicalMovementState(
                        before, runner.actors()[0].physicalMovementObservation()),
                "Runner publishes complete braking authority from actual ordinary motion");
        while (runner.seconds < info.endSeconds + 1)
            require(runner.step(document), "Runner executes native brake and extended hold");
        for (const auto& actor : runner.actors())
            require(actor.velocity == Vec3{} && actor.acceleration == Vec3{} && !actor.arrived
                        && !actor.parked,
                    "stopped Runner never reports fabricated arrival");
        const auto refused = runner.prepareInitialBrakingCohort(document, controlled(budget));
        require(!refused.published && refused.requested && refused.status == Status::unsupportedPlan
                    && runner.initialBraking.published,
                "unsupported replacement preserves installed receipt and reports its capability "
                "refusal");
        const auto output =
            std::filesystem::temp_directory_path() / "rgn-initial-braking-report.json";
        saveRunReport(document, runner, output);
        std::ifstream stream(output);
        auto report = nlohmann::json::parse(stream);
        require(report.at("initial_braking").at("published") == true
                    && report.at("reserved_execution").at("origin") == "initial_braking"
                    && report.at("reserved_execution").at("maximum_workspace_bytes")
                           == budget->maximum(),
                "report retains explicit origin, work and ledger without startup permission");
        stream.close();
        const std::array modes{MovementPredictionMode::tracking,
                               MovementPredictionMode::brakingPrefix};
        StationaryCohortGrant grant{16, 4, 100000};
        grant.trackingMargin = document.reservationRecovery.trackingMargin;
        grant.forecast.start(runner.seconds).step(Runner::timeStep).steps(8192).hold(1);
        auto tooSmall = grant;
        tooSmall.forecast.maximumSteps = info.physicalSteps;
        const auto rejected = runner.prepareRestedStationaryCohort(document, tooSmall, modes);
        require(!rejected.published && rejected.status == Status::budgetExceeded
                    && rejected.consumedWork->physicalSteps == info.physicalSteps
                    && runner.reservedExecutionAudit().execution.active,
                "initial forecasts are not refunded by an exhausted handoff grant");
        const auto stationary = runner.prepareRestedStationaryCohort(document, grant, modes);
        if (!stationary.published)
            std::cerr << "handoff refused status=" << static_cast<unsigned>(stationary.status)
                      << " steps=" << stationary.preparation.physicalSteps
                      << " checks=" << stationary.preparation.certificateChecks << '\n';
        require(stationary.published
                    && stationary.inheritedWork->physicalSteps == info.physicalSteps
                    && stationary.consumedWork->physicalSteps
                           == info.physicalSteps + stationary.preparation.physicalSteps
                    && runner.initialBraking.transferred
                    && runner.reservedExecutionAudit().maximumBytes == budget->maximum(),
                "rested transfer inherits controls and cumulative work without changing ledger");
        for (std::size_t i = 0;
             i < 4096 && (!runner.actors()[0].arrived || !runner.actors()[1].arrived);
             ++i)
            require(runner.step(document), "transferred cohort executes its native routes");
        require(runner.actors()[0].arrived && runner.actors()[1].arrived,
                "braking then real stationary cohort transfer reaches both destinations");
        saveRunReport(document, runner, output);
        {
            std::ifstream transferred(output);
            const auto json = nlohmann::json::parse(transferred);
            require(json.at("reserved_execution").at("origin") == "stationary_cohort"
                        && json.at("initial_braking").at("transferred") == true
                        && json.at("cohort_preparation").at("inherited_work").at("physical_steps")
                               == info.physicalSteps,
                    "report retains both phases and the current execution authority");
        }
        require(runner.reset(document) && !runner.initialBraking.requested
                    && !runner.reservedExecutionAudit().retained,
                "reset retires authority and receipt without retry");
        require(budget->used() == 0, "reset releases braking ownership");
        saveRunReport(document, runner, output);
        std::ifstream reset(output);
        report = nlohmann::json::parse(reset);
        require(!report.contains("initial_braking")
                    && !report.at("reserved_execution").contains("origin"),
                "reset report carries no stale receipt");
        reset.close();
        std::filesystem::remove(output);
    }
    std::cout << "real-Recast consumers=2\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "scene argument required");
        rested_handoff_test::contracts();
        braking_hold_test::capturedHold();
        playback();
        playback(true);
        refusals();
        publicationCallbacks();
        runnerConsumer(argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
