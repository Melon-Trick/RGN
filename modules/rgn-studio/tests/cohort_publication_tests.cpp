#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <new>
#include <span>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>
#include <rgn_test/composition_cases.h>

#include "assertions.h"
#include "cohort_publication_grant_contract.h"
#include "cohort_publication_gate_contract.h"
#include "stationary_guidance_fixture.h"

namespace {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
using stationary_guidance_test::Fixture;
constexpr float dt = .03125F;
void composedCapabilities(const char* path) {
    std::unique_ptr<FILE, CompositionFileCloser> source(std::fopen(path, "r"));
    require(bool(source), "shared composed capability corpus opens");
    CompositionCase row{};
    std::size_t count{};
    constexpr std::array domains{
        navigation_domains::ground, navigation_domains::volume, navigation_domains::surface};
    for (; read_composition_case(source.get(), &row) == 7;) {
        require(row.domain < domains.size(), "composition input domain index");
        for (float scale : {.5F, 1.F, 2.F})
            for (bool reverse : {false, true}) {
                Fixture fixture(scale, false, reverse);
                fixture.document.arrivalPlacement.guidanceRouting =
                    NavigationIncrementalSettings{}.fineGraph(false);
                fixture.document.reservationRecovery.goalHoldSeconds = 1;
                fixture.document.actors[fixture.mover].navigationDomain = domains[row.domain];
                fixture.actors[fixture.mover].velocity.x = row.velocity * scale;
                StationaryCohortGrant grant{16, row.orders, row.checks};
                grant.forecast.step(.03125F).steps(8192).hold(1);
                grant.trackingMargin = .025F * scale;
                QueryControl control;
                control.memoryBudget = std::make_shared<RetainedMemoryBudget>(1U << 22);
                constexpr std::array modes{MovementPredictionMode::tracking,
                                           MovementPredictionMode::brakingPrefix};
                auto candidate = prepareStationaryActorCohort(
                    fixture.document, fixture.actors, 0, grant, modes, control);
                require(static_cast<unsigned>(candidate.info().status) == row.studio_status,
                        "host capture/native composition reports the declared receipt");
                if (candidate.info().status == MovementPreparationStatus::success) {
                    const auto published = candidate.publish(fixture.document, fixture.actors, 0);
                    require(bool(published),
                            "supported native capability admits complete host cohort");
                } else
                    require(!fixture.actors[fixture.mover].reservation,
                            "refused composed capability publishes no host binding");
                std::cout << "composition_studio " << row.name << " scale=" << scale
                          << " reverse=" << reverse
                          << " status=" << static_cast<unsigned>(candidate.info().status) << '\n';
                ++count;
            }
    }
    require(count == 48 && std::feof(source.get()), "complete shared host capability corpus");
}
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
class RecoveryLifetime final : public IRestedArrivalRetarget {
public:
    RestedRetargetAudit observed;
    std::size_t updates{};
    void update(const Document&, std::span<ActorState>, float, bool) override {
        ++updates;
    }
    const RestedRetargetAudit& audit() const noexcept override {
        return observed;
    }
};
void recoveryRetirement() {
    for (const auto phase : {RestedRetargetPhase::idle,
                             RestedRetargetPhase::braking,
                             RestedRetargetPhase::published}) {
        auto concrete = std::make_shared<RecoveryLifetime>();
        concrete->observed.phase = phase;
        concrete->observed.attempts = 3;
        concrete->observed.brakingForecastSteps = 17;
        concrete->observed.status = PathStatus::noPath;
        std::shared_ptr<IRestedArrivalRetarget> owner = concrete;
        const std::weak_ptr<IRestedArrivalRetarget> weak = owner;
        concrete.reset();
        RestedRetargetAudit audit;
        auto retired = retireRestedArrivalRetarget(owner, audit);
        require(!owner && !weak.expired() && retired
                    && audit.phase
                           == (phase == RestedRetargetPhase::braking
                                   ? RestedRetargetPhase::transferred
                                   : phase)
                    && audit.attempts == 3 && audit.brakingForecastSteps == 17
                    && audit.publications == 0 && audit.status == PathStatus::noPath,
                "retirement preserves counters and retains old resources until commit ends");
        require(!retireRestedArrivalRetarget(owner, audit) && !weak.expired()
                    && audit.attempts == 3,
                "retiring an empty slot neither reclaims the live token nor invents an audit");
        require(static_cast<const RecoveryLifetime&>(*retired).updates == 0,
                "ownership transfer never reruns the recovery");
        retired.reset();
        require(weak.expired(), "the returned retirement token owns the final resource release");
    }
}
void brakingRecoveryHandoff(float scale, bool rotated, bool reversed) {
    Fixture f(scale, rotated, reversed);
    configure(f);
    auto& actor = f.actors[f.mover];
    actor.velocity = rotated ? Vec3{0, .1F * scale, 0} : Vec3{.1F * scale, 0, 0};
    auto recovery = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
    recovery->update(f.document, f.actors, dt, true);
    require(recovery->audit().phase == RestedRetargetPhase::braking
                && recovery->audit().brakingForecastSteps > 0,
            "a real recovery owner authorizes its native braking forecast");
    LocalAvoidanceSystem solver;
    std::array<ActorMotionPublication, 2> staging;
    for (auto& member : f.actors)
        member.avoidanceId = *solver.addAgent(member.position);
    std::size_t frames{};
    while (frames < 4096 && (actor.velocity != Vec3{} || actor.acceleration != Vec3{})) {
        auto state = actor.physicalMovementObservation();
        const auto command = actor.controller.update(state, dt);
        require(command.valid, "the original native controller brakes physically");
        motion_detail::applyCommand(state, command, dt);
        actor.proposedMotion = state;
        actor.movement = command;
        require(publishActorMotionFrame(
                    std::span{&actor, 1}, std::span{staging.data(), 1}, solver, solver, dt, 4096)
                        .status
                    == ActorPublicationStatus::success,
                "publish every actual braking step, without synthesizing rest");
        ++frames;
    }
    require(frames > 0 && actor.velocity == Vec3{} && actor.acceleration == Vec3{},
            "the native brake reaches exact physical rest before transfer");
    const auto initial = actor.physicalMovementObservation();
    const auto fixed = f.actors[f.fixed].physicalMovementObservation();
    double seconds = static_cast<double>(frames) * dt;
    auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
    auto transaction = prepareStationaryActorCohort(
        f.document, f.actors, seconds, grant(dt, seconds), modes, control(budget));
    auto published = transaction.publish(f.document, f.actors, seconds);
    require(
        published
            && motion_detail::identicalMovementState(initial, actor.physicalMovementObservation()),
        "a braking controller transfers from its observed rest without pose changes");
    const std::weak_ptr<IRestedArrivalRetarget> weak = recovery;
    RestedRetargetAudit audit;
    auto retired = retireRestedArrivalRetarget(recovery, audit);
    require(!recovery && !weak.expired() && audit.phase == RestedRetargetPhase::transferred
                && audit.attempts == 1 && audit.publications == 0,
            "retire the actual old owner only after the new authority is installed");
    retired.reset();
    require(weak.expired(), "the retired recovery is no longer retained during execution");
    bool arrived{};
    for (std::size_t step = 0; step < 4096 && !arrived; ++step) {
        const auto result = published.execution->advance(f.actors, seconds);
        require(result.status == MovementContinuationStatus::success
                    && publishActorMotionFrame(f.actors, staging, solver, solver, dt, 4096).status
                           == ActorPublicationStatus::success,
                "only the reserved native continuation advances the transferred cohort");
        published.execution->applied(f.actors);
        seconds = result.nextSeconds;
        arrived = actor.movement.reachedPathEnd;
        require(motion_detail::identicalMovementState(
                    fixed, f.actors[f.fixed].physicalMovementObservation()),
                "the fixed participant remains bitwise unchanged");
    }
    require(arrived && actor.velocity == Vec3{} && actor.acceleration == Vec3{},
            "the transferred movement finishes at rest");
}
void brakingRecoveryHandoff() {
    for (float scale : {.5F, 1.F, 2.F})
        for (bool rotated : {false, true})
            for (bool reversed : {false, true})
                brakingRecoveryHandoff(scale, rotated, reversed);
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
void persistedGrantCodec(const std::filesystem::path& output) {
    Document document(InitialScene::empty);
    auto source = documentJson(document);
    source["stationary_cohort"] = {{"enabled", true},
                                   {"maximum_bodies", 16},
                                   {"maximum_orders", 4},
                                   {"maximum_certificate_checks", 100000},
                                   {"tracking_margin", .025F},
                                   {"time_step", Runner::timeStep},
                                   {"maximum_steps", 8192},
                                   {"goal_hold_seconds", 1.},
                                   {"prediction_modes", {0, 1}},
                                   {"maximum_workspace_bytes", 1U << 22},
                                   {"maximum_seconds", 2.5}};
    const auto file = output / "grant.json";
    std::ofstream(file) << source.dump();
    const auto copy = loadDocument(file);
    const auto saved = documentJson(copy);
    require(saved.contains("stationary_cohort")
                && saved.at("stationary_cohort") == source.at("stationary_cohort")
                && documentJson(copy.snapshot()).at("stationary_cohort")
                       == source.at("stationary_cohort"),
            "explicit collective grant survives scene codec and snapshot without opt-in loss");
    for (const auto field : {"maximum_bodies",
                             "maximum_orders",
                             "maximum_certificate_checks",
                             "maximum_workspace_bytes",
                             "prediction_modes"}) {
        auto omitted = source;
        omitted["stationary_cohort"].erase(field);
        std::ofstream(file) << omitted.dump();
        const auto ungranted = loadDocument(file);
        require(!ungranted.stationaryCohort.ready(),
                "omitted required collective ceiling or modes never creates permission");
    }
    auto old = source;
    old["editor_schema"] = reservedExecutionSceneSchemaVersion;
    old.erase("stationary_cohort");
    std::ofstream(file) << old.dump();
    const auto legacy = loadDocument(file);
    require(!legacy.stationaryCohort.execution.enabled && !legacy.stationaryCohort.ready(),
            "schema9 retains its ordinary pipeline without a new grant");
    for (const auto& invalid :
         {nlohmann::json(-1), nlohmann::json(true), nlohmann::json("quota"), nlohmann::json(1.5)}) {
        auto bad = source;
        bad["stationary_cohort"]["maximum_bodies"] = invalid;
        std::ofstream(file) << bad.dump();
        bool refused{};
        try {
            static_cast<void>(loadDocument(file));
        } catch (const std::exception&) {
            refused = true;
        }
        require(refused, "malformed collective ceiling cannot become an implicit grant");
    }
    for (const auto& invalid : {nlohmann::json::array(),
                                nlohmann::json::array({-1}),
                                nlohmann::json::array({99}),
                                nlohmann::json::array({true}),
                                nlohmann::json::array({.5}),
                                nlohmann::json("mode")}) {
        auto bad = source;
        bad["stationary_cohort"]["prediction_modes"] = invalid;
        std::ofstream(file) << bad.dump();
        bool refused{};
        try {
            static_cast<void>(loadDocument(file));
        } catch (const std::exception&) {
            refused = true;
        }
        require(refused, "collective modes preserve the native identity contract");
    }
}
void configuredRefusals(Document& document, Runner& runner) {
    const auto chosen = document.stationaryCohort;
    for (unsigned missing = 0; missing < 7; ++missing) {
        document.stationaryCohort = chosen;
        auto& policy = document.stationaryCohort;
        if (missing == 0)
            policy.execution.enabled = false;
        if (missing == 1)
            policy.execution.maximumWorkspaceBytes = 0;
        if (missing == 2)
            policy.grant.maximumBodies = 0;
        if (missing == 3)
            policy.grant.maximumOrders = 0;
        if (missing == 4)
            policy.grant.maximumCertificateChecks = 0;
        if (missing == 5)
            policy.modes.reset();
        if (missing == 6)
            policy.execution.maximumSeconds = 1e300;
        const auto refused = runner.prepareConfiguredStationaryCohort(document);
        require(!refused.published && !runner.reservedExecutionAudit().retained
                    && runner.stationaryCohort.requestedGrant && runner.seconds == 0
                    && !runner.actors()[0].reservation && !runner.actors()[1].reservation,
                "configured refusal cannot publish, change observations or create permission");
    }
    document.stationaryCohort = chosen;
}
void movingHandoffRefusal(const Document& document) {
    Runner moving;
    require(moving.rebuild(document) && moving.step(document), "real moving cohort frame");
    const auto before = moving.actors()[0].physicalMovementObservation();
    require(before.velocity != Vec3{} || before.acceleration != Vec3{},
            "the refused observation actually has momentum");
    moving.stationaryGuidance.phase = RestedRetargetPhase::braking;
    const auto refused = moving.prepareConfiguredStationaryCohort(document);
    require(!refused.published && refused.status == MovementPreparationStatus::unsupportedPlan
                && !moving.reservedExecutionAudit().retained
                && motion_detail::identicalMovementState(
                    before, moving.actors()[0].physicalMovementObservation())
                && moving.stationaryGuidance.phase == RestedRetargetPhase::braking
                && moving.step(document),
            "a braking audit never authorizes moving input or changes its ordinary pipeline");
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
    document.stationaryCohort.execution = {true, 1U << 22, 0};
    document.stationaryCohort.grant = grant(Runner::timeStep);
    document.stationaryCohort.modes = std::vector(modes.begin(), modes.end());
    const auto configured = output / "configured.json";
    saveDocument(document, configured);
    document = loadDocument(configured);
    movingHandoffRefusal(document);
    Runner runner;
    require(runner.rebuild(document), "real Studio native Ground consumer rebuilt");
    require(!runner.stationaryCohort.requestedGrant && !runner.reservedExecutionAudit().retained,
            "loading and rebuilding a persisted grant never invoke it");
    configuredRefusals(document, runner);
    // Eligibility regression only: the physical snapshot is genuinely at rest.
    // Recovery-owner lifetime is tested separately; this public audit is not
    // a simulation of an intervening braking trajectory.
    if (ordinaryMode == AvoidanceIntentMode::reactiveOnly)
        runner.stationaryGuidance.phase = RestedRetargetPhase::braking;
    else
        runner.restedRetarget.phase = RestedRetargetPhase::braking;
    const auto result = runner.prepareConfiguredStationaryCohort(document);
    require(result.published && runner.reservedExecutionAudit().execution.active,
            "Runner owns complete private cohort publication");
    require(document.avoidanceIntents.mode == ordinaryMode,
            "explicit cohort execution preserves the ordinary scene policy");
    require(!runner.prepareConfiguredStationaryCohort(document).published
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
                && reserved.at("maximum_workspace_bytes")
                       == document.stationaryCohort.execution.maximumWorkspaceBytes,
            "saved report transports actual cohort receipt and cumulative execution allowance");
    const auto late = runner.prepareConfiguredStationaryCohort(document);
    require(!late.published && late.requestedGrant
                && late.requestedGrant->forecast.startSeconds == runner.seconds
                && runner.seconds > 0 && runner.stationaryCohort.published,
            "a later explicit request binds current time and preserves the installed receipt");
    require(runner.reset(document) && !runner.reservedExecutionAudit().retained,
            "reset clears the retired collective owner without invoking persisted permission");
    saveRunReport(document, runner, output / "reset.json");
    std::ifstream resetStream(output / "reset.json");
    const auto resetReport = nlohmann::json::parse(resetStream);
    require(!resetReport.contains("cohort_preparation")
                && !resetReport.at("reserved_execution").contains("origin"),
            "ordinary reports do not inherit a retired cohort permission");
}
} // namespace
int main(int argc, char** argv) try {
    require(argc == 2 || argc == 3, "fixture and optional composition corpus paths");
    if (argc == 3)
        composedCapabilities(argv[2]);
    cohort_publication_test::frozenGrant();
    publicationAndExecution();
    recoveryRetirement();
    brakingRecoveryHandoff();
    lateRefusals();
    callbacksAndBudget();
    const auto output = std::filesystem::current_path() / "cohort-publication-tests";
    std::filesystem::create_directories(output);
    persistedGrantCodec(output);
    runnerConsumer(argv[1], output, AvoidanceIntentMode::reactiveOnly);
    const auto certified = output / "certified";
    std::filesystem::create_directories(certified);
    runnerConsumer(argv[1], certified, AvoidanceIntentMode::certifiedRecovery);
    cohort_gate_test::run(output);
    std::cout
        << "cohort_publication_variants=12 late_refusals=7 budget_caps=4 runner_arrivals=4 "
           "codec_omissions=5 codec_malformed=10 configured_refusals=14 "
           "recovery_retirement_phases=3 moving_handoff_refusals=2 real_braking_handoffs=12\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
