#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/avoidance/avoidance_settings.h>
#include <rgn/motion/avoidance/physical_avoidance.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/avoidance/prepared_avoidance_intents.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_constraint_execution.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <future>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/avoidance/runtime.h>
#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/scene/document.h>

#include "../src/coordination/arrival/guidance_support.h"
#include "assertions.h"
#include "stationary_guidance_fixture.h"

namespace {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
using stationary_guidance_test::Fixture;
using stationary_guidance_test::Ground;
using stationary_guidance_test::NarrowTangentChord;
void assignedSubsetEligibility() {
    for (float scale : {.5F, 1.F, 2.F})
        for (bool rotated : {false, true})
            for (bool reverse : {false, true}) {
                Fixture f(scale, rotated, reverse);
                f.document.actors[f.mover].controller.arrivalRadius(20 * scale);
                const auto original = *f.actors[f.mover].arrivalSubset;
                const auto position = f.actors[f.mover].position;
                auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
                owner->update(f.document, f.actors, 1.F / 60, true);
                require(owner->audit().publications == 1 && f.actors[f.mover].position == position
                            && f.actors[f.mover].arrivalSubset->position == original.position
                            && f.actors[f.mover].arrivalSubset->tolerance == original.tolerance
                            && !f.actors[f.mover].arrived && !f.actors[f.mover].parked,
                        "guidance remains eligible outside its assigned subset even inside the "
                        "broad original region");
            }
}
void routes() {
    std::size_t variants{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool pose : {false, true})
            for (bool order : {false, true})
                for (auto mode : {SmoothingMode::linear, SmoothingMode::cubicHermite})
                    for (auto kind : {BodyKind::capsule, BodyKind::box}) {
                        Fixture f(scale, pose, order, mode, kind);
                        auto& actor = f.actors[f.mover];
                        const auto position = actor.position;
                        const auto target = actor.targets.front();
                        const auto subset = *actor.arrivalSubset;
                        const auto parkedPath =
                            f.actors[f.fixed].controller.motionPlan()->sharedPath();
                        std::weak_ptr<const Path> retired =
                            actor.controller.motionPlan()->sharedPath();
                        auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
                        owner->update(f.document, f.actors, 1.F / 60, true);
                        require(owner->audit().publications == 1 && owner->audit().endpoints == 1,
                                "stationary guidance publishes a complete guarded recovery");
                        const auto* plan = actor.controller.motionPlan();
                        require(actor.position == position && actor.targets.front() == target
                                    && actor.arrivalSubset->position == subset.position
                                    && actor.arrivalSubset->tolerance == subset.tolerance
                                    && actor.stationaryGuided && !actor.restedRetargeted
                                    && !actor.arrived && !actor.parked,
                                "real detour preserves observation, original target and precision");
                        require(plan->path().points.size() > 2
                                    && plan->path().points.front().position == position
                                    && plan->path().points.back().position == subset.position,
                                "native route goes around the parked occupation");
                        require(
                            actor.preview && !actor.preview->spans.empty()
                                && f.actors[f.fixed].controller.motionPlan()->sharedPath()
                                       == parkedPath
                                && retired.expired(),
                            "actual preview retained, parked peer untouched, old source retired");
                        for (std::size_t i = 1; i < plan->path().points.size(); ++i)
                            require(plan->constraint()->permitsSegment(
                                        plan->path().points[i - 1].position,
                                        plan->path().points[i].position,
                                        0),
                                    "every native chord retains the parked-body certificate");
                        require(!plan->constraint()->permitsSegment(position, target, 0),
                                "retained support rejects a later shortcut through the body");
                        owner->update(f.document, f.actors, 1.F / 60, true);
                        require(owner->audit().publications == 1,
                                "guidance cannot reset by replaying update");
                        ++variants;
                    }
    std::cout << "stationary guide variants " << variants << '\n';
}
void refusals() {
    for (unsigned mode = 0; mode < 9; ++mode) {
        Fixture f;
        const auto original = f.actors[f.mover].controller.motionPlan()->sharedPath();
        if (mode == 0)
            f.document.arrivalPlacement.guidancePairChecks = 1;
        if (mode == 1)
            f.document.actors[f.mover].incremental.maximumNodes = 2;
        if (mode == 2)
            f.document.actors[f.mover].incremental.useFineGraph = true;
        if (mode == 3)
            f.ground->callback = [&] { ++f.ground->revision; };
        if (mode == 4)
            f.ground->callback = [&] { ++f.document.revision; };
        if (mode == 5)
            f.document.actors[f.mover].query.execution.memoryBudget =
                std::make_shared<RetainedMemoryBudget>(1048576);
        if (mode == 6)
            f.document.avoidanceIntents.settings.execution.deadline =
                std::chrono::steady_clock::now() - std::chrono::seconds(1);
        if (mode == 7)
            f.document.arrivalPlacement.maximumPreparationBytes = 1;
        if (mode == 8)
            f.ground->allowed = false;
        auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
        owner->update(f.document, f.actors, 1.F / 60, true);
        require(owner->audit().publications == 0 && owner->audit().status != PathStatus::success
                    && !f.actors[f.mover].stationaryGuided
                    && f.actors[f.mover].controller.motionPlan()->sharedPath() == original
                    && !f.actors[f.mover].controller.isBraking(),
                "configuration, quota, stale source and oracle refusals preserve the live plan");
        if (mode == 2 || mode == 5)
            require(f.actors[f.mover].controller.progress().status
                            == NavigationProgressStatus::stalled
                        && owner->audit().brakingForecastSteps == 0
                        && owner->audit().brakingFrames == 0,
                    "known unsupported configuration refuses before resetting progress or braking");
        const auto attempts = owner->audit().attempts;
        owner->update(f.document, f.actors, 1.F / 60, true);
        require(owner->audit().attempts == attempts,
                "refusal does not restart a hidden geometry budget");
    }
}
void independentRouting() {
    for (const auto algorithm : {IncrementalAlgorithm::reverseLpa,
                                 IncrementalAlgorithm::dStarLite,
                                 IncrementalAlgorithm::batchBellmanFord}) {
        for (bool reversed : {false, true}) {
            for (const auto& [visibility, name] : stationaryVisibilityNames) {
                static_cast<void>(name);
                Fixture f(1, false, reversed);
                f.document.arrivalPlacement.guidanceVisibilityPolicy = visibility;
                auto& source = f.document.actors[f.mover].incremental;
                source.fineGraph().nodes(1);
                const auto before = source;
                auto& selected = f.document.arrivalPlacement.guidanceRouting.emplace();
                selected.strategy(algorithm).fineGraph(false);
                auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
                owner->update(f.document, f.actors, 1.F / 60, true);
                if (visibility == StationaryVisibilityPolicy::deferred
                    && algorithm == IncrementalAlgorithm::batchBellmanFord) {
                    require(owner->audit().status == PathStatus::invalidRequest
                                && owner->audit().publications == 0
                                && owner->audit().brakingFrames == 0
                                && owner->audit().brakingForecastSteps == 0 && source == before,
                            "explicit deferred batch refuses before braking without fallback");
                    continue;
                }
                require(owner->audit().status == PathStatus::success
                            && owner->audit().publications == 1
                            && f.actors[f.mover].stationaryGuided && source == before,
                        "independent graph routing preserves provider fine capture and its quotas");
            }
        }
    }
    for (unsigned failure = 0; failure < 4; ++failure) {
        Fixture f;
        auto& source = f.document.actors[f.mover].incremental;
        source.fineGraph();
        const auto before = source;
        const auto original = f.actors[f.mover].controller.motionPlan()->sharedPath();
        auto& selected = f.document.arrivalPlacement.guidanceRouting.emplace();
        if (failure == 0)
            selected.nodes(2);
        if (failure == 1)
            selected.memory(std::make_shared<RetainedMemoryBudget>(1048576));
        if (failure == 2)
            selected.fineGraph();
        if (failure == 3)
            selected.compute(NavigationComputeBackend::vulkan)
                .strategy(IncrementalAlgorithm::reverseLpa);
        auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
        owner->update(f.document, f.actors, 1.F / 60, true);
        require(
            owner->audit().publications == 0
                && owner->audit().status
                       == (failure == 0 ? PathStatus::budgetExceeded : PathStatus::invalidRequest)
                && source == before && !f.actors[f.mover].controller.isBraking()
                && f.actors[f.mover].controller.motionPlan()->sharedPath() == original,
            "guide quota and unsupported capability cannot borrow a different configuration");
        if (failure != 0)
            require(owner->audit().brakingFrames == 0 && owner->audit().brakingForecastSteps == 0,
                    "incompatible dedicated routing refuses before braking");
    }
}
void retainedQuotaAndControls() {
    using namespace arrival_detail;
    auto budget = std::make_shared<RetainedMemoryBudget>(65536);
    auto ground = std::make_shared<Ground>();
    auto bodies = std::make_shared<StationaryBodies>();
    bodies->push_back({{}, {}, {}, {}, .5F});
    QueryControl actor, global;
    const auto flag = std::make_shared<std::atomic_bool>(false);
    actor.addRuntimeCancellationFlag(flag);
    auto support = std::make_shared<StationaryGuidanceSupport>(
        ground, bodies, NavigationStationaryGroundBody{{}, {}, {}, {}, .5F}, 0, 1);
    require(support->configure(actor, global, budget) == PathStatus::success,
            "retained control composition admitted");
    support->finishProposal();
    require(support->permitsSegment({-2, 0, 0}, {0, 2, 0}, 0)
                && support->permitsSegment({-2, 0, 0}, {0, 2, 0}, 0)
                && support->workSnapshot().pairChecks == 0
                && support->status() == PathStatus::success,
            "proven diagonal clearance consumes no narrow preparation credit");
    auto tangentBodies = std::make_shared<StationaryBodies>();
    tangentBodies->push_back(NarrowTangentChord::sphere);
    auto charged = std::make_shared<StationaryGuidanceSupport>(
        ground, tangentBodies, NarrowTangentChord::sphere, 0, 1);
    require(charged->configure(actor, global, budget) == PathStatus::success,
            "tangent control composition admitted");
    charged->finishProposal();
    require(charged->permitsSegment(NarrowTangentChord::from, NarrowTangentChord::to, 0)
                && charged->workSnapshot().pairChecks == 1
                && !charged->permitsSegment(NarrowTangentChord::from, NarrowTangentChord::to, 0)
                && charged->status() == PathStatus::budgetExceeded
                && charged->workSnapshot().pairChecks == 1,
            "later preparation queries spend the same cumulative quota without resetting");
    for (bool globalSignal : {false, true}) {
        QueryControl a, g;
        (globalSignal ? g : a).addRuntimeCancellationFlag(flag);
        StationaryGuidanceSupport oracle(ground, bodies, {{}, {}, {}, {}, .5F}, 0, 100);
        flag->store(false);
        require(oracle.configure(a, g, budget) == PathStatus::success,
                "all runtime flags retained");
        oracle.finishProposal();
        flag->store(true);
        require(!oracle.contains({-2, 0, 0}) && oracle.status() == PathStatus::cancelled,
                "actor and global nested cancellation remain effective after preparation");
    }
    charged.reset();
    support.reset();
    require(budget->used() == 0, "retained signal leases retire with their support");
}
void typedQueryProvenance() {
    using namespace arrival_detail;
    class TypedGround final : public TrajectoryConstraint, public ClassifiedTrajectoryQueries {
    public:
        TrajectorySegmentStatus result{TrajectorySegmentStatus::permitted};
        Ground geometry;
        bool concurrentTrajectoryQueries() const noexcept override {
            return false;
        }
        TrajectoryConstraintStamp stamp() const override {
            return geometry.stamp();
        }
        bool contains(Vec3 point) const override {
            return geometry.contains(point);
        }
        bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
            return classifySegment(from, to, radius) == TrajectorySegmentStatus::permitted;
        }
        TrajectorySegmentStatus classifySegment(Vec3, Vec3, float) const override {
            return result;
        }
    };
    auto budget = std::make_shared<RetainedMemoryBudget>(65536);
    auto terrain = std::make_shared<TypedGround>();
    auto bodies = std::make_shared<StationaryBodies>();
    const auto from = NarrowTangentChord::from, to = NarrowTangentChord::to;
    {
        StationaryGuidanceSupport source(terrain, bodies, {{}, {}, {}, {}, .5F}, 0, 20);
        require(source.configure({}, {}, budget) == PathStatus::success, "typed controls admitted");
        source.finishProposal();
        for (const auto result : {TrajectorySegmentStatus::permitted,
                                  TrajectorySegmentStatus::rejected,
                                  TrajectorySegmentStatus::invalidRequest,
                                  TrajectorySegmentStatus::budgetExceeded,
                                  TrajectorySegmentStatus::staleSource,
                                  TrajectorySegmentStatus::cancelled,
                                  TrajectorySegmentStatus::timedOut,
                                  TrajectorySegmentStatus::unclassifiedRefusal}) {
            terrain->result = result;
            require(classifyTrajectorySegment(source, from, to, 0) == result,
                    "nested terrain result belongs to the current call, not a sticky last error");
        }
        auto legacy = std::make_shared<Ground>();
        legacy->allowed = false;
        StationaryGuidanceSupport unknown(legacy, bodies, {{}, {}, {}, {}, .5F}, 0, 20);
        require(unknown.configure({}, {}, budget) == PathStatus::success,
                "legacy controls admitted");
        unknown.finishProposal();
        require(classifyTrajectorySegment(unknown, from, to, 0)
                    == TrajectorySegmentStatus::unclassifiedRefusal,
                "nested legacy false stays unknown");
    }
    terrain->result = TrajectorySegmentStatus::permitted;
    bodies->push_back(NarrowTangentChord::sphere);
    for (unsigned failure = 0; failure < 4; ++failure) {
        QueryControl actor;
        const auto flag = std::make_shared<std::atomic_bool>(false);
        actor.addRuntimeCancellationFlag(flag);
        StationaryGuidanceSupport source(
            terrain, bodies, NarrowTangentChord::sphere, 0, failure == 0 ? 0 : 20);
        require(source.configure(actor, {}, budget) == PathStatus::success,
                "local controls admitted");
        source.finishProposal();
        if (failure == 1)
            flag->store(true);
        if (failure == 2)
            terrain->geometry.onStamp = [&] { ++terrain->geometry.revision; };
        const auto expected = std::array{TrajectorySegmentStatus::budgetExceeded,
                                         TrajectorySegmentStatus::cancelled,
                                         TrajectorySegmentStatus::staleSource,
                                         TrajectorySegmentStatus::rejected};
        require(classifyTrajectorySegment(source, from, failure == 3 ? Vec3{2, 0, 0} : to, 0)
                    == expected[failure],
                "local resource, cancellation, generation and collision have distinct results");
        terrain->geometry.onStamp = {};
    }
    require(budget->used() == 0, "typed queries retain no per-query allocation");
}
void concurrentQuota() {
    using namespace arrival_detail;
    auto budget = std::make_shared<RetainedMemoryBudget>(65536);
    auto ground = std::make_shared<Ground>();
    auto bodies = std::make_shared<StationaryBodies>();
    bodies->push_back(NarrowTangentChord::sphere);
    StationaryGuidanceSupport oracle(ground, bodies, NarrowTangentChord::sphere, 0, 20);
    require(oracle.configure({}, {}, budget) == PathStatus::success,
            "concurrent support controls admitted");
    oracle.proposalWork().pairChecks = 5;
    oracle.finishProposal();
    require(oracle.concurrentTrajectoryQueries(),
            "worker capability follows sealed concurrent terrain");
    std::atomic_size_t accepted{};
    {
        std::vector<std::jthread> workers;
        // For W fixture workers, reserve O(W) handle storage once. Launch/join work
        // and OS allocations are excluded; the same W workers and queries still run.
        // This reduces vector-growth constants, not asymptotic work or measured CPU.
        workers.reserve(8);
        for (unsigned worker = 0; worker < 8; ++worker)
            workers.emplace_back([&] {
                for (unsigned query = 0; query < 100; ++query)
                    if (oracle.permitsSegment(NarrowTangentChord::from, NarrowTangentChord::to, 0))
                        ++accepted;
            });
    }
    require(accepted.load() <= 15 && oracle.workSnapshot().pairChecks == 20
                && oracle.status() == PathStatus::budgetExceeded,
            "workers share original proposal credits without overspending or wraparound");
    bool sealed{};
    try {
        oracle.finishProposal();
    } catch (const std::logic_error&) {
        sealed = true;
    }
    require(sealed && oracle.workSnapshot().pairChecks == 20,
            "sealed proposal cannot reset lifetime credits");
    ground->concurrent = false;
    require(!oracle.concurrentTrajectoryQueries(),
            "unsupported terrain never advertises worker access");
}
void executionScope() {
    using namespace arrival_detail;
    auto budget = std::make_shared<RetainedMemoryBudget>(65536);
    auto ground = std::make_shared<Ground>();
    auto bodies = std::make_shared<StationaryBodies>();
    bodies->push_back(NarrowTangentChord::sphere);
    StationaryGuidanceSupport oracle(ground, bodies, NarrowTangentChord::sphere, 0, 1);
    require(oracle.configure({}, {}, budget) == PathStatus::success, "execution controls admitted");
    oracle.finishProposal();
    require(oracle.permitsSegment(NarrowTangentChord::from, NarrowTangentChord::to, 0),
            "preparation consumes its exact allowance");
    oracle.beginExecution();
    std::atomic_size_t accepted{};
    {
        std::vector<std::jthread> workers;
        // Same O(W) handle storage and unchanged worker/query count as above;
        // reserve excludes repeated growth, not thread launch, join or OS costs.
        workers.reserve(8);
        for (unsigned worker = 0; worker < 8; ++worker)
            workers.emplace_back([&] {
                for (unsigned query = 0; query < 100; ++query)
                    if (oracle.permitsSegment(NarrowTangentChord::from, NarrowTangentChord::to, 0))
                        ++accepted;
            });
    }
    require(accepted.load() == 800 && oracle.preparationChecks() == 1
                && oracle.workSnapshot().pairChecks == 801
                && oracle.status() == PathStatus::success,
            "search-free execution is body-bounded, with original preparation credits and lifetime "
            "telemetry intact");
    require(!oracle.permitsSegment({-2, 0, 0}, {2, 0, 0}, 0),
            "execution still refuses actual body intersection");
}
void fittingBoundary() {
    Fixture baseline(1, false, false, SmoothingMode::cubicHermite);
    auto owner = makeStationaryArrivalGuidance(baseline.document.arrivalPlacement);
    owner->update(baseline.document, baseline.actors, 1.F / 60, true);
    require(owner->audit().publications == 1, "fitting boundary baseline publishes");
    const auto spent = stationaryGuidanceDiagnostics(baseline.actors[baseline.mover].controller)
                           .preparationPairChecks;
    require(spent > 1, "detour has measured preparation work");
    Fixture limited(1, false, false, SmoothingMode::cubicHermite);
    limited.document.arrivalPlacement.guidancePairChecks = spent - 1;
    auto refused = makeStationaryArrivalGuidance(limited.document.arrivalPlacement);
    refused->update(limited.document, limited.actors, 1.F / 60, true);
    require(refused->audit().publications == 0
                && refused->audit().status == PathStatus::budgetExceeded,
            "one below actual proposal/fitting/controller preparation work refuses explicitly");
}
void nativeWorkerCapture() {
    Fixture f;
    auto recovery = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
    recovery->update(f.document, f.actors, 1.F / 60, true);
    require(recovery->audit().publications == 1, "worker fixture publishes real guidance");
    auto runtime = createOrcaRuntime(AvoidanceSettings{});
    auto& solver = runtime->solver();
    auto* physical = queryPhysicalAvoidance(solver);
    auto* preparation = queryPhysicalAvoidancePreparation(solver);
    require(physical && preparation, "native preparation capabilities available");
    std::array<AvoidanceMotionIntent, 2> sources;
    for (std::size_t i = 0; i < f.actors.size(); ++i) {
        auto& actor = f.actors[i];
        const auto& profile = f.document.actors[i].profile;
        AvoidanceAgentSettings settings;
        settings.radius = profile.radius;
        settings.maximumSpeed = profile.maximumSpeed;
        const auto id = solver.addAgent(actor.position + actor.avoidanceOffset, settings);
        require(id.has_value(), "worker agent admitted");
        const auto* plan = actor.controller.motionPlan();
        AvoidanceMotionSettings motion;
        motion.offset(actor.avoidanceOffset)
            .support(motion_detail::MotionPlanSupportAccess::retain(*plan),
                     plan->clearanceRadius());
        require(physical->observeMotion(*id, profile, actor.observedMovement(), motion),
                "worker observes immutable guidance support");
        if (i == f.mover) {
            const auto command = actor.controller.update(actor.observedMovement(), 1.F / 60);
            require(command.valid && solver.setPreferredVelocity(*id, command.desiredVelocity),
                    "worker source command prepared");
        } else {
            require(solver.setPreferredVelocity(*id, {}), "parked worker source holds occupation");
        }
        sources[i] = {*id, i == f.mover ? &actor.controller : nullptr, actor.routeRevision};
    }
    AvoidanceIntentSettings settings;
    settings.forecast(AvoidanceForecastAlgorithm::stopping);
    auto captured = preparation->captureIntents(sources,
                                                settings,
                                                AvoidanceIntentCaptureStart::preparedCommand,
                                                AvoidanceIntentExecutionThread::worker);
    std::cout << "guidance worker capture " << static_cast<unsigned>(captured.result.status)
              << " forecast " << static_cast<unsigned>(captured.result.forecastStatus) << '\n';
    require(captured.work && captured.result.status == AvoidanceIntentStatus::success,
            "native worker admission accepts the retained guidance capability");
    auto worker = std::async(std::launch::async, [&] { captured.work->execute(); });
    worker.get();
    require(captured.work->ready() && captured.work->diagnostic()
                && captured.work->diagnostic()->status == AvoidanceIntentStatus::success,
            "real native intent forecast executes on worker through guidance support");
    captured.work.reset();
}

void finalPermissionGate() {
    for (bool reverse : {false, true}) {
        Fixture reference(1, false, reverse);
        reference.ground->stampCalls.store(0);
        auto baseline = makeStationaryArrivalGuidance(reference.document.arrivalPlacement);
        baseline->update(reference.document, reference.actors, 1.F / 60, true);
        require(baseline->audit().publications == 1, "permission gate reference publishes");
        const auto lastStamp = reference.ground->stampCalls.load();
        require(lastStamp > 2, "permission gate includes a complete final source read-set");
        for (unsigned change = 0; change < 4; ++change) {
            Fixture f(1, false, reverse);
            bool revoked{};
            const auto original = f.actors[f.mover].controller.motionPlan()->sharedPath();
            f.ground->stampCalls.store(0);
            f.ground->onStamp = [&] {
                if (f.ground->stampCalls.load() == lastStamp) {
                    revoked = true;
                    if (change == 1)
                        f.document.arrivalPlacement.enabled = false;
                    else if (change == 0)
                        f.document.arrivalPlacement.allowStationaryGuidance = false;
                    else if (change == 2)
                        f.document.arrivalPlacement.guidanceVisibilityPolicy =
                            StationaryVisibilityPolicy::deferred;
                    else
                        f.document.arrivalPlacement.guidanceRouting.emplace().nodes(1);
                }
            };
            auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
            owner->update(f.document, f.actors, 1.F / 60, true);
            require(f.ground->stampCalls.load() == lastStamp && revoked,
                    "the final oracle actually revoked the live grant without changing geometry");
            require(owner->audit().publications == 0
                        && owner->audit().status == PathStatus::invalidRequest
                        && !f.actors[f.mover].stationaryGuided
                        && !f.actors[f.mover].controller.isBraking()
                        && f.actors[f.mover].controller.motionPlan()->sharedPath() == original,
                    "late permission revocation cannot publish a cohort prefix");
        }
    }
}

void sourceQueryRequirements() {
    for (bool reverse : {false, true}) {
        for (unsigned mode = 0; mode < 6; ++mode) {
            Fixture f(1, false, reverse);
            auto& query = f.document.actors[f.mover].query;
            if (mode == 0)
                query.search.algorithm = SearchAlgorithm::kinematicAStar;
            if (mode == 1)
                query.traversal.clearanceWeight = 1;
            if (mode == 2)
                query.traversal.fixedTraversalCost = 1;
            if (mode == 3)
                query.traversal.slopeWeight = 1;
            if (mode == 4)
                query.traversal.actionWeight = 1;
            if (mode == 5)
                query.kinematic.requireGoalDirection = true;
            const auto original = f.actors[f.mover].controller.motionPlan()->sharedPath();
            auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
            owner->update(f.document, f.actors, 1.F / 60, true);
            require(owner->audit().publications == 0
                        && owner->audit().status == PathStatus::invalidRequest
                        && owner->audit().brakingForecastSteps == 0
                        && owner->audit().brakingFrames == 0
                        && f.actors[f.mover].controller.progress().status
                               == NavigationProgressStatus::stalled
                        && !f.actors[f.mover].stationaryGuided
                        && f.actors[f.mover].controller.motionPlan()->sharedPath() == original,
                    "geometric recovery cannot silently discard source query requirements");
        }
    }
}
} // namespace
int main() {
    try {
        independentRouting();
        assignedSubsetEligibility();
        sourceQueryRequirements();
        finalPermissionGate();
        routes();
        refusals();
        retainedQuotaAndControls();
        typedQueryProvenance();
        concurrentQuota();
        executionScope();
        fittingBoundary();
        nativeWorkerCapture();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
