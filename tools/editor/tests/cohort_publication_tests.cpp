#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/planning/core/query_options.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <new>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/scene_io.h>

#include "assertions.h"
#include "stationary_guidance_fixture.h"

namespace {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
using stationary_guidance_test::Fixture;
constexpr float dt = .03125F;
constexpr std::array modes{MovementPredictionMode::tracking, MovementPredictionMode::brakingPrefix};
StationaryCohortGrant grant(float step = dt, double seconds = 0) {
    StationaryCohortGrant result{16, 4, 100000};
    result.trackingMargin = .025F;
    result.forecast.step(step).start(seconds).steps(8192).hold(1);
    return result;
}
QueryControl control(const std::shared_ptr<RetainedMemoryBudget>& budget) {
    QueryControl result;
    result.memoryBudget = budget;
    return result;
}
void configure(Fixture& f) {
    f.document.avoidanceIntents.mode = AvoidanceIntentMode::reactiveOnly;
    f.document.arrivalPlacement.guidanceRouting = NavigationIncrementalSettings{}.fineGraph(false);
    f.document.reservationRecovery.goalHoldSeconds = 1;
}
void publicationAndExecution() {
    for (float scale : {.5F, 1.F, 2.F})
        for (bool rotated : {false, true})
            for (bool reversed : {false, true}) {
                auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
                {
                    Fixture f(scale, rotated, reversed);
                    configure(f);
                    LocalAvoidanceSystem solver;
                    std::array<ActorMotionPublication, 2> staging;
                    for (auto& actor : f.actors)
                        actor.avoidanceId = *solver.addAgent(actor.position);
                    // Binding must preserve physical data that the legacy
                    // unbound point observation intentionally does not expose.
                    f.actors[f.fixed].dynamics.motion.state.transform.forward = {0, 1, 0};
                    f.actors[f.fixed].physicalSupport = NavigationSupportState::supported;
                    const auto moverBefore = f.actors[f.mover].physicalMovementObservation();
                    const auto fixedBefore = f.actors[f.fixed].physicalMovementObservation();
                    const auto oldPath = f.actors[f.mover].controller.motionPlan()->sharedPath();
                    auto transaction = prepareStationaryActorCohort(
                        f.document, f.actors, 0, grant(), modes, control(budget));
                    if (transaction.info().status != MovementPreparationStatus::success)
                        std::cerr << "cohort status="
                                  << static_cast<unsigned>(transaction.info().status) << " native="
                                  << static_cast<unsigned>(transaction.info().preparation.status)
                                  << " execution="
                                  << static_cast<unsigned>(transaction.info().execution)
                                  << " reservation="
                                  << static_cast<unsigned>(transaction.info().reservation.status)
                                  << '\n';
                    require(transaction.info().status == MovementPreparationStatus::success,
                            "rested cohort prepares privately");
                    require(!f.actors[f.mover].reservation && !f.actors[f.fixed].reservation
                                && f.actors[f.mover].controller.motionPlan()->sharedPath()
                                       == oldPath,
                            "preparation publishes no actor prefix");
                    auto published = transaction.publish(f.document, f.actors, 0);
                    require(bool(published) && transaction.info().published,
                            "whole private transaction published");
                    require(motion_detail::identicalMovementState(
                                moverBefore, f.actors[f.mover].observedMovement())
                                && motion_detail::identicalMovementState(
                                    fixedBefore, f.actors[f.fixed].observedMovement()),
                            "publication changes no physical observation");
                    require(!transaction.publish(f.document, f.actors, 0),
                            "single publication authority");
                    bool arrived{};
                    double seconds{};
                    for (std::size_t step = 0; step < 4096 && !arrived; ++step) {
                        const auto result = published.execution->advance(f.actors, seconds);
                        require(result.status == MovementContinuationStatus::success,
                                "prepared cohort native step");
                        require(publishActorMotionFrame(f.actors, staging, solver, solver, dt, 4096)
                                        .status
                                    == ActorPublicationStatus::success,
                                "complete physical publication");
                        published.execution->applied(f.actors);
                        const auto& mover = f.actors[f.mover];
                        arrived = mover.movement.reachedPathEnd;
                        seconds = result.nextSeconds;
                        require(motion_detail::identicalMovementState(
                                    fixedBefore, f.actors[f.fixed].observedMovement()),
                                "parked participant never moves");
                    }
                    require(arrived && f.actors[f.mover].velocity == Vec3{}
                                && f.actors[f.mover].acceleration == Vec3{},
                            "native candidate finishes at rest");
                }
                require(budget->used() == 0, "last actor/transaction/execution releases admission");
            }
}
void lateRefusals() {
    for (unsigned kind = 0; kind < 7; ++kind) {
        Fixture f;
        configure(f);
        auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
        auto signal = std::make_shared<std::atomic_bool>(false);
        f.document.actors[f.fixed].query.execution.cancellationFlag = signal;
        auto transaction =
            prepareStationaryActorCohort(f.document, f.actors, 0, grant(), modes, control(budget));
        require(transaction.info().status == MovementPreparationStatus::success,
                "late refusal prepared");
        const auto before = f.actors[f.mover].controller.motionPlan()->sharedPath();
        if (kind == 0)
            ++f.document.revision;
        if (kind == 1)
            f.actors[f.mover].targets.front().x += 1;
        if (kind == 2)
            ++f.actors[f.fixed].routeRevision;
        if (kind == 3)
            f.actors[f.fixed].velocity.x = .1F;
        if (kind == 4)
            signal->store(true);
        if (kind == 5)
            ++f.ground->revision;
        if (kind == 6)
            f.document.arrivalPlacement.guidancePairChecks += 1;
        require(!transaction.publish(f.document, f.actors, 0) && !transaction.info().published
                    && !f.actors[f.mover].reservation && !f.actors[f.fixed].reservation
                    && f.actors[f.mover].controller.motionPlan()->sharedPath() == before
                    && budget->used() == 0,
                "final source/control refusal preserves whole live group");
    }
}
void callbacksAndBudget() {
    for (unsigned kind = 0; kind < 4; ++kind) {
        Fixture f;
        configure(f);
        auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
        bool queried{};
        f.ground->onStamp = [&] { queried = true; };
        if (kind == 0)
            f.actors[f.mover].velocity.x = .1F;
        if (kind == 1)
            f.document.actors[f.mover].query.traversal.fixedTraversalCost = 1;
        if (kind == 2)
            f.document.actors[f.mover].query.kinematic.requireGoalDirection = true;
        if (kind == 3)
            f.actors[f.mover].groundProvider.reset();
        const auto transaction =
            prepareStationaryActorCohort(f.document, f.actors, 0, grant(), modes, control(budget));
        require(transaction.info().status == MovementPreparationStatus::unsupportedPlan && !queried
                    && budget->used() == 0 && !f.actors[f.mover].reservation,
                "unsupported motion or source semantics refuse before world callbacks");
    }
    for (const auto maximum :
         {std::size_t{1}, std::size_t{4096}, std::size_t{65536}, std::size_t{1U << 22}}) {
        auto budget = std::make_shared<RetainedMemoryBudget>(maximum);
        {
            Fixture f;
            configure(f);
            auto transaction = prepareStationaryActorCohort(
                f.document, f.actors, 0, grant(), modes, control(budget));
            require(transaction.info().status == MovementPreparationStatus::success
                        || transaction.info().status == MovementPreparationStatus::budgetExceeded,
                    "one ledger admits or refuses the entire private transaction");
        }
        require(budget->used() == 0, "private refusal/destruction releases all admitted payload");
    }
    Fixture f;
    configure(f);
    auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
    bool mutated{};
    f.ground->onStamp = [&] {
        if (!mutated) {
            mutated = true;
            ++f.actors[f.fixed].routeRevision;
        }
    };
    auto transaction =
        prepareStationaryActorCohort(f.document, f.actors, 0, grant(), modes, control(budget));
    require(transaction.info().status == MovementPreparationStatus::success && mutated,
            "host mutation during world callback observed");
    require(!transaction.publish(f.document, f.actors, 0) && budget->used() == 0,
            "plain host read-set follows every source callback");
    f.ground->onStamp = [] { throw std::bad_alloc{}; };
    bool propagated{};
    try {
        static_cast<void>(
            prepareStationaryActorCohort(f.document, f.actors, 0, grant(), modes, control(budget)));
    } catch (const std::bad_alloc&) {
        propagated = true;
    }
    require(propagated && budget->used() == 0,
            "foreign allocation exception is not a private budget refusal");
}
void runnerConsumer(const char* path,
                    const std::filesystem::path& output,
                    AvoidanceIntentMode ordinaryMode) {
    auto document = loadDocument(path);
    document.ground.maximumInspectionCells = 0;
    document.inspection.capacity(2048);
    document.actors.assign(2, ActorDefinition{});
    document.actors[0].start = {-4, 0, 0};
    document.actors[0].goal = {4, 0, 0};
    document.actors[1].start = {0, -4, 0};
    document.actors[1].goal = {0, 4, 0};
    for (auto& actor : document.actors) {
        actor.profile.radius = .15F;
        actor.profile.height = .3F;
        actor.controller.arrivalRadius(.2F);
    }
    document.avoidanceIntents.mode = ordinaryMode;
    document.arrivalPlacement.guidanceRouting = NavigationIncrementalSettings{}.fineGraph(false);
    document.arrivalPlacement.guidancePairChecks = 100000;
    Runner runner;
    require(runner.rebuild(document), "real Studio native Ground consumer rebuilt");
    auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
    const auto result = runner.prepareStationaryCohort(
        document, grant(Runner::timeStep, runner.seconds), modes, control(budget));
    require(result.published && runner.reservedExecutionAudit().execution.active,
            "Runner owns complete private cohort publication");
    require(document.avoidanceIntents.mode == ordinaryMode,
            "explicit cohort execution preserves the ordinary scene policy");
    require(!runner.prepareStationaryCohort(
                       document, grant(Runner::timeStep, runner.seconds), modes, control(budget))
                    .published
                && runner.stationaryCohort.published,
            "refused second request preserves the installed receipt");
    saveRunReport(document, runner, output / "initial.json");
    for (std::size_t step = 0;
         step < 4096 && (!runner.actors()[0].arrived || !runner.actors()[1].arrived);
         ++step) {
        const bool advanced = runner.step(document);
        if (!advanced)
            std::cerr
                << "Runner failure at " << runner.seconds << ": " << runner.message << " native="
                << static_cast<unsigned>(runner.reservedExecutionAudit().execution.status)
                << " id=" << runner.reservedExecutionAudit().execution.identity << " reservation="
                << static_cast<unsigned>(
                       runner.reservedExecutionAudit().execution.reservation.status)
                << " support="
                << static_cast<unsigned>(
                       stationaryGuidanceDiagnostics(runner.actors()[1].controller).status)
                << " checks="
                << stationaryGuidanceDiagnostics(runner.actors()[1].controller).work.pairChecks
                << '\n';
        require(advanced, "Runner executes sole native cohort owner");
    }
    require(runner.actors()[0].arrived && runner.actors()[1].arrived,
            "both actual Studio Ground routes finish with coherent native execution");
    const auto reportPath = output / "cohort.json";
    saveRunReport(document, runner, reportPath);
    std::ifstream stream(reportPath);
    const auto report = nlohmann::json::parse(stream);
    const auto& receipt = report.at("cohort_preparation");
    const auto& reserved = report.at("reserved_execution");
    require(receipt.at("published").get<bool>()
                && receipt.at("requested_grant").at("maximum_orders")
                       == result.requestedGrant->maximumOrders
                && receipt.at("physical_steps") == result.preparation.physicalSteps
                && reserved.at("origin") == "stationary_cohort"
                && reserved.at("status")
                       == static_cast<unsigned>(runner.reservedExecutionAudit().execution.status)
                && reserved.at("enabled").get<bool>() && reserved.at("maximum_seconds").is_null()
                && reserved.at("maximum_workspace_bytes") == budget->maximum(),
            "saved report transports actual cohort receipt and cumulative execution allowance");
    require(runner.reset(document), "reset clears the retired collective owner");
    saveRunReport(document, runner, output / "reset.json");
    std::ifstream resetStream(output / "reset.json");
    const auto resetReport = nlohmann::json::parse(resetStream);
    require(!resetReport.contains("cohort_preparation")
                && !resetReport.at("reserved_execution").contains("origin"),
            "ordinary reports do not inherit a retired cohort permission");
}
} // namespace
int main(int argc, char** argv) try {
    require(argc == 2, "fixture path");
    publicationAndExecution();
    lateRefusals();
    callbacksAndBudget();
    const auto output = std::filesystem::current_path() / "cohort-publication-tests";
    std::filesystem::create_directories(output);
    runnerConsumer(argv[1], output, AvoidanceIntentMode::reactiveOnly);
    const auto certified = output / "certified";
    std::filesystem::create_directories(certified);
    runnerConsumer(argv[1], certified, AvoidanceIntentMode::certifiedRecovery);
    std::cout << "cohort_publication_variants=12 late_refusals=7 budget_caps=4 runner_arrivals=4\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
