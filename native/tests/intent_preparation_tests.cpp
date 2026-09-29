#include <beyond_the_stars/motion/avoidance/intents/intent_preparation.h>

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <exception>
#include <future>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>

#include "beyond_the_stars/motion/avoidance/avoidance_motion.h"
#include "beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h"
#include "beyond_the_stars/motion/avoidance/physical_avoidance_intents.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/trajectory/motion_plan.h"
#include "beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint_execution.h"
#include "physical_intent_fixture.h"
using namespace physical_intent_test;
namespace {
struct Gate {
    std::mutex mutex;
    std::condition_variable condition;
    bool entered{}, released{};
};
class WorkerSupport final : public TrajectoryConstraint, public ConcurrentTrajectoryQueries {
public:
    explicit WorkerSupport(bool allowed = true)
        : allowed_(allowed), owner_(std::this_thread::get_id()) {}
    bool concurrentTrajectoryQueries() const noexcept override {
        return allowed_;
    }
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 71, revision.load()};
    }
    bool contains(Vec3 p) const override {
        return p.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        if (std::this_thread::get_id() != owner_) {
            ++workerCalls;
            if (gate) {
                std::unique_lock lock(gate->mutex);
                gate->entered = true;
                gate->condition.notify_all();
                gate->condition.wait(lock, [&] { return gate->released; });
            }
        }
        if (std::this_thread::get_id() != owner_ && throwOnWorker)
            throw std::runtime_error("worker oracle exception");
        return a.finite() && b.finite() && radius >= 0;
    }
    std::shared_ptr<Gate> gate;
    mutable std::atomic_size_t workerCalls;
    std::atomic_uint64_t revision{1};
    std::atomic_bool throwOnWorker;

private:
    bool allowed_;
    std::thread::id owner_;
};
void supportFixture(Fixture& f, const std::shared_ptr<WorkerSupport>& support) {
    Path path;
    path.points = {{{0, 0, 0}}, {{3, 0, 0}}};
    require(
        f.controller.setMotionPlan(MotionPlan::buildConstrained(path, support, f.profile.radius)),
        "worker fixture constrained plan");
    f.runtime.agents[0].support = support;
    f.runtime.agents[0].stamp = support->stamp();
    f.prefer();
}
void sameState(const MovementState& a, const MovementState& b) {
    require(a.position == b.position && a.velocity == b.velocity && a.acceleration == b.acceleration
                && a.support == b.support,
            "async and synchronous physical state exactly equal");
}
void runOnExistingHostWorker(const std::shared_ptr<IntentPreparation>& work) {
    // Mirrors SceneJob scheduling. The native object creates no thread or pool.
    auto future = std::async(std::launch::async, [&work] { executeIntentPreparation(*work); });
    future.get();
}
void heartbeatAndEquivalence(bool required) {
    Fixture reference, candidate;
    auto support = std::make_shared<WorkerSupport>();
    supportFixture(candidate, support);
    auto control = std::make_shared<RetainedMemoryBudget>(2U * 1024U * 1024U);
    AvoidanceIntentSettings settings;
    settings.execution.memoryBudget = control;
    MotionIntentAdmission original, prepared;
    auto captured =
        required ? prepared.begin(candidate.runtime, candidate.sources, settings, true)
                 : captureIntentPreparation(candidate.runtime, candidate.sources, settings, true);
    require(captured.work && captured.result.status == AvoidanceIntentStatus::success,
            "owner capture accepted");
    require(candidate.runtime.commits == 0, "capture publishes no step");
    support->gate = std::make_shared<Gate>();
    auto future =
        std::async(std::launch::async, [&captured] { executeIntentPreparation(*captured.work); });
    {
        std::unique_lock lock(support->gate->mutex);
        require(support->gate->condition.wait_for(
                    lock, std::chrono::seconds(2), [&] { return support->gate->entered; }),
                "worker entered retained callback");
    }
    std::size_t uiHeartbeats{};
    for (std::size_t i = 0; i < 60; ++i) {
        require(future.wait_for(std::chrono::seconds(0)) == std::future_status::timeout,
                "owner polls without blocking while forecast runs");
        require(candidate.runtime.commits == 0, "pending forecast cannot publish physical state");
        ++uiHeartbeats;
    }
    {
        std::lock_guard lock(support->gate->mutex);
        support->gate->released = true;
        support->gate->condition.notify_all();
    }
    future.get();
    require(uiHeartbeats == 60 && support->workerCalls > 0,
            "UI owner remained responsive while native work was pending");
    require(captured.work->diagnostic()->status == AvoidanceIntentStatus::success,
            "worker complete forecast succeeds");
    const auto direct = original.step(reference.runtime, reference.sources, {});
    const auto adopted =
        required ? prepared.finish(*captured.work, candidate.runtime, candidate.sources, settings)
                 : prepared.adoptPrepared(
                       *captured.work, candidate.runtime, candidate.sources, settings, 0);
    require(direct.admission == AvoidanceAdmission::forecast
                && adopted.admission == AvoidanceAdmission::forecast
                && direct.forecastSteps == adopted.forecastSteps
                && direct.pairChecks == adopted.pairChecks,
            "same native work and admission as synchronous path");
    sameState(reference.runtime.agents[0].state, candidate.runtime.agents[0].state);
    for (std::size_t i = 0; i < 2000; ++i) {
        reference.prefer();
        candidate.prefer();
        const auto a = original.step(reference.runtime, reference.sources, {});
        const auto b = prepared.step(candidate.runtime, candidate.sources, settings);
        require(a.applied() && b.applied(), "both full trajectories continue");
        sameState(reference.runtime.agents[0].state, candidate.runtime.agents[0].state);
        const auto& state = candidate.runtime.agents[0].state;
        if (state.velocity == Vec3{} && state.acceleration == Vec3{})
            break;
        require(i != 1999, "both trajectories reach terminal rest");
    }
    std::cout << "owner_heartbeats=" << uiHeartbeats << " full_state_equivalence=1\n";
}
void initialObservationDoesNotAdvanceHost() {
    Fixture f;
    auto support = std::make_shared<WorkerSupport>();
    supportFixture(f, support);
    const auto plan = *f.controller.motionPlan();
    require(f.controller.setMotionPlan(plan), "reset initial host tracking");
    f.runtime.agents[0].preferred = {};
    const auto before = f.controller.progress();
    auto captured = captureIntentPreparation(
        f.runtime, f.sources, {}, true, IntentCaptureStart::controllerObservation);
    require(bool(captured.work), "initial private command capture");
    const auto after = f.controller.progress();
    require(before.pathPointIndex == after.pathPointIndex
                && before.referenceRemainingDistance == after.referenceRemainingDistance
                && before.secondsWithoutProgress == after.secondsWithoutProgress
                && f.runtime.commits == 0,
            "initial preparation never advances host tracking or body");
    runOnExistingHostWorker(captured.work);
    MotionIntentAdmission admission;
    require(admission.retainPrepared(*captured.work),
            "initial private cache retained without publishing");
    require(f.runtime.commits == 0, "initial prime emits no physical step");
    f.prefer();
    require(admission.step(f.runtime, f.sources, {}).admission
                == AvoidanceAdmission::retainedForecast,
            "first real controller update consumes identical primed command");
}
void exactSuffixAndStale() {
    for (int mutation = 0; mutation < 5; ++mutation) {
        Fixture f;
        auto support = std::make_shared<WorkerSupport>();
        supportFixture(f, support);
        auto captured = captureIntentPreparation(f.runtime, f.sources, {}, true);
        require(bool(captured.work), "suffix capture");
        runOnExistingHostWorker(captured.work);
        constexpr std::size_t elapsed = 8;
        for (std::size_t i = 0; i < elapsed; ++i) {
            const std::array<Vec3, 1> command{f.runtime.agents[0].preferred};
            require(f.runtime.prepareForecast(command).status == AvoidanceStepStatus::success,
                    "real prefix certified");
            f.runtime.commitReactive();
            f.prefer();
        }
        require(f.runtime.commits == elapsed, "prefix advanced by real certified steps only");
        if (mutation == 1)
            f.runtime.agents[0].state.position.x += .001F;
        if (mutation == 2)
            ++f.sources[0].revision;
        if (mutation == 3)
            f.runtime.agents[0].preferred.x += .001F;
        if (mutation == 4)
            f.runtime.agents[0].effectiveMaximumSpeed -= .01F;
        const auto commits = f.runtime.commits;
        MotionIntentAdmission admission;
        const auto result =
            admission.adoptPrepared(*captured.work, f.runtime, f.sources, {}, elapsed);
        if (mutation == 0)
            require(result.applied() && f.runtime.commits == commits + 1,
                    "exact common suffix adopted at observed fixed step");
        else
            require(result.status == AvoidanceIntentStatus::stale && !result.applied()
                        && f.runtime.commits == commits,
                    "divergent suffix is not published");
    }
}
void pendingCancellationAndLifetime() {
    for (bool changeStamp : {false, true}) {
        Fixture f;
        auto support = std::make_shared<WorkerSupport>();
        supportFixture(f, support);
        auto ledger = std::make_shared<RetainedMemoryBudget>(2ULL * 1024ULL * 1024ULL);
        auto cancel = std::make_shared<std::atomic_bool>();
        AvoidanceIntentSettings settings;
        settings.execution.memoryBudget = ledger;
        settings.execution.cancellationFlag = cancel;
        auto capture = captureIntentPreparation(f.runtime, f.sources, settings, true);
        require(bool(capture.work) && ledger->used() > 0, "capture charges owned storage");
        require(!capture.work->ready() && !capture.work->diagnostic(),
                "pending work never exposes partial result");
        MotionIntentAdmission admission;
        require(
            !admission.adoptPrepared(*capture.work, f.runtime, f.sources, settings, 0).applied(),
            "pending work cannot publish");
        support->gate = std::make_shared<Gate>();
        auto future =
            std::async(std::launch::async, [&capture] { executeIntentPreparation(*capture.work); });
        {
            std::unique_lock lock(support->gate->mutex);
            require(support->gate->condition.wait_for(
                        lock, std::chrono::seconds(2), [&] { return support->gate->entered; }),
                    "pending worker gate");
        }
        require(!capture.work->releasable(), "pending release refused before destruction");
        if (changeStamp)
            ++support->revision;
        else
            cancel->store(true);
        {
            std::lock_guard lock(support->gate->mutex);
            support->gate->released = true;
            support->gate->condition.notify_all();
        }
        future.get();
        const auto result = *capture.work->diagnostic();
        require(result.status
                    == (changeStamp ? AvoidanceIntentStatus::stale
                                    : AvoidanceIntentStatus::interrupted),
                "pending mutation retained as typed refusal");
        require(!admission.adoptPrepared(*capture.work, f.runtime, f.sources, {}, 0).applied()
                    && f.runtime.commits == 0,
                "refused worker cannot deliver late motion");
        require(capture.work->releasable(), "completed work releasable by capture owner");
        capture.work.reset();
        require(ledger->used() == 0, "discarded worker releases capture and forecast ledgers");
    }
    Fixture f;
    auto support = std::make_shared<WorkerSupport>();
    supportFixture(f, support);
    auto capture = captureIntentPreparation(f.runtime, f.sources, {}, true);
    runOnExistingHostWorker(capture.work);
    MotionIntentAdmission admission;
    auto wrong = std::async(std::launch::async, [&] {
        require(!capture.work->releasable(), "wrong-thread release refused");
        return admission.adoptPrepared(*capture.work, f.runtime, f.sources, {}, 0);
    });
    require(!wrong.get().applied() && f.runtime.commits == 0,
            "nonowner cannot adopt completed work");
    const auto calls = support->workerCalls.load();
    runOnExistingHostWorker(capture.work);
    require(support->workerCalls == calls, "completed work executes exactly once");
    require(admission.adoptPrepared(*capture.work, f.runtime, f.sources, {}, 0).applied(),
            "owner adopts once");
    require(!admission.adoptPrepared(*capture.work, f.runtime, f.sources, {}, 0).applied()
                && f.runtime.commits == 1,
            "double adoption cannot commit twice");
}
void finalReleaseRemainsOnOwner() {
    for (int outcome = 0; outcome < 4; ++outcome) {
        Fixture f;
        const auto owner = std::this_thread::get_id();
        std::atomic_bool released{}, wrongThread{};
        auto support = std::shared_ptr<WorkerSupport>(new WorkerSupport, [&](WorkerSupport* value) {
            wrongThread = std::this_thread::get_id() != owner;
            released = true;
            delete value;
        });
        supportFixture(f, support);
        auto cancel = std::make_shared<std::atomic_bool>();
        AvoidanceIntentSettings settings;
        settings.execution.cancellationFlag = cancel;
        auto capture = captureIntentPreparation(f.runtime, f.sources, settings, true);
        auto gate = std::make_shared<Gate>();
        support->gate = gate;
        auto future =
            std::async(std::launch::async, [&] { executeIntentPreparation(*capture.work); });
        {
            std::unique_lock lock(gate->mutex);
            require(gate->condition.wait_for(
                        lock, std::chrono::seconds(2), [&] { return gate->entered; }),
                    "release worker gate");
        }
        if (outcome == 1)
            cancel->store(true);
        if (outcome == 2)
            ++support->revision;
        if (outcome == 3)
            support->throwOnWorker = true;
        f.controller.clear();
        f.runtime.agents[0].support.reset();
        support.reset();
        require(!released, "capture pins support after every source owner closes");
        {
            std::lock_guard lock(gate->mutex);
            gate->released = true;
            gate->condition.notify_all();
        }
        future.get();
        require(!released, "worker completion never performs final host release");
        require(capture.work->releasable(), "only owner retires completed graph");
        capture.work.reset();
        require(released && !wrongThread,
                "host custom deleter called on owner after success/refusal");
    }
}
void retainedCandidateCancellation() {
    {
        Fixture f;
        auto support = std::make_shared<WorkerSupport>();
        supportFixture(f, support);
        auto flag = std::make_shared<std::atomic_bool>();
        AvoidanceIntentSettings settings;
        settings.execution.cancellationFlag = flag;
        auto capture = captureIntentPreparation(f.runtime, f.sources, settings, true);
        runOnExistingHostWorker(capture.work);
        flag->store(true);
        MotionIntentAdmission admission;
        require(!admission.retainPrepared(*capture.work) && f.runtime.commits == 0,
                "cancellation before retain refuses candidate publication");
    }
    for (int phase : {0, 1, 2}) {
        Fixture f;
        auto support = std::make_shared<WorkerSupport>();
        supportFixture(f, support);
        auto jobFlag = std::make_shared<std::atomic_bool>();
        AvoidanceIntentSettings job;
        job.execution.cancellationFlag = jobFlag;
        auto capture = captureIntentPreparation(f.runtime, f.sources, job, true);
        runOnExistingHostWorker(capture.work);
        MotionIntentAdmission admission;
        require(admission.retainPrepared(*capture.work),
                "retain publishes candidate without movement");
        require(f.runtime.commits == 0, "retain has no physical side effect");
        capture.work.reset();
        jobFlag->store(true);
        AvoidanceIntentSettings live;
        auto liveFlag = std::make_shared<std::atomic_bool>();
        live.execution.cancellationFlag = liveFlag;
        if (phase == 1)
            liveFlag->store(true);
        if (phase == 2)
            f.runtime.cancelDuringCertificate = liveFlag;
        const auto result = admission.step(f.runtime, f.sources, live);
        if (phase == 0)
            require(result.admission == AvoidanceAdmission::retainedForecast && result.applied()
                        && result.forecastSteps == 0 && f.runtime.commits == 1,
                    "cancellation after retain cannot revoke a published candidate");
        else
            require(result.status == AvoidanceIntentStatus::interrupted && !result.applied()
                        && f.runtime.commits == 0,
                    "live cancellation before or inside certificate prevents physical publication");
    }
}
void exactCaptureQuotas() {
    Fixture f;
    auto support = std::make_shared<WorkerSupport>();
    supportFixture(f, support);
    auto ledger = std::make_shared<RetainedMemoryBudget>(2ULL * 1024ULL * 1024ULL);
    AvoidanceIntentSettings settings;
    settings.execution.memoryBudget = ledger;
    auto capture = captureIntentPreparation(f.runtime, f.sources, settings, true);
    require(bool(capture.work), "measure complete capture including public wrapper payload");
    const auto local = capture.result.retainedBytes, shared = ledger->used();
    capture.work.reset();
    require(ledger->used() == 0, "capture cleanup releases admitted wrapper payload");
    settings.maximumBytes = local;
    capture = captureIntentPreparation(f.runtime, f.sources, settings, true);
    require(bool(capture.work), "exact local capture quota accepts");
    capture.work.reset();
    --settings.maximumBytes;
    capture = captureIntentPreparation(f.runtime, f.sources, settings, true);
    require(!capture.work && capture.result.status == AvoidanceIntentStatus::budgetExhausted,
            "one byte below local capture quota refuses");
    settings.maximumBytes = 2ULL * 1024ULL * 1024ULL;
    settings.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(shared);
    capture = captureIntentPreparation(f.runtime, f.sources, settings, true);
    require(bool(capture.work), "exact shared capture quota accepts");
    capture.work.reset();
    settings.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(shared - 1);
    capture = captureIntentPreparation(f.runtime, f.sources, settings, true);
    require(!capture.work && capture.result.status == AvoidanceIntentStatus::budgetExhausted
                && settings.execution.memoryBudget->used() == 0,
            "one byte below shared capture quota refuses and releases");
}
void affinityCancellationAndOwnership() {
    Fixture f;
    require(captureIntentPreparation(f.runtime, f.sources, {}, true).result.status
                == AvoidanceIntentStatus::unsupportedCapability,
            "undeclared host affinity rejected before enqueue");
    auto support = std::make_shared<WorkerSupport>(false);
    supportFixture(f, support);
    require(!captureIntentPreparation(f.runtime, f.sources, {}, true).work
                && support->workerCalls == 0,
            "explicit caller affinity rejected");
    auto ownerOnly = captureIntentPreparation(f.runtime, f.sources, {}, false);
    require(bool(ownerOnly.work), "owner-thread preparation remains available");
    runOnExistingHostWorker(ownerOnly.work);
    require(ownerOnly.work->diagnostic()->status == AvoidanceIntentStatus::unsupportedCapability
                && support->workerCalls == 0,
            "owner-only work cannot invoke callback on worker");
    support = std::make_shared<WorkerSupport>();
    supportFixture(f, support);
    auto cancelled = std::make_shared<std::atomic_bool>();
    AvoidanceIntentSettings settings;
    settings.execution.cancellationFlag = cancelled;
    auto work = captureIntentPreparation(f.runtime, f.sources, settings, true);
    cancelled->store(true);
    runOnExistingHostWorker(work.work);
    require(work.work->diagnostic()->status == AvoidanceIntentStatus::interrupted
                && f.runtime.commits == 0,
            "cancelled captured work cannot publish");
    cancelled->store(false);
    work = captureIntentPreparation(f.runtime, f.sources, settings, true);
    runOnExistingHostWorker(work.work);
    f.runtime.cancelDuringCertificate = cancelled;
    MotionIntentAdmission admission;
    const auto denied = admission.adoptPrepared(*work.work, f.runtime, f.sources, {}, 0);
    require(denied.status == AvoidanceIntentStatus::interrupted && !denied.applied()
                && f.runtime.commits == 0,
            "job cancellation during final certificate wins even when live control differs");
    f.runtime.cancelDuringCertificate.reset();
    cancelled->store(false);
    work = captureIntentPreparation(f.runtime, f.sources, {}, true);
    f.controller.clear();
    runOnExistingHostWorker(work.work);
    require(work.work->diagnostic()->status == AvoidanceIntentStatus::success,
            "captured native controller survives source destruction");
    AvoidanceIntentSettings tiny;
    tiny.maximumBytes = 1;
    Fixture fresh;
    require(captureIntentPreparation(fresh.runtime, fresh.sources, tiny, false).result.status
                == AvoidanceIntentStatus::budgetExhausted,
            "capture budget admitted before owning arrays");
}
void requiredStepEquivalence() {
    for (bool limited : {false, true}) {
        Fixture direct, deferred;
        MotionIntentAdmission original, pending;
        AvoidanceIntentSettings settings;
        if (limited)
            settings.maximumForecastSteps = 1;
        const auto expected = original.step(direct.runtime, direct.sources, settings);
        auto capture = pending.begin(deferred.runtime, deferred.sources, settings, false);
        require(capture.work && !capture.result.applied() && deferred.runtime.commits == 0,
                "required step suspends before publication");
        require(
            !pending.finish(*capture.work, deferred.runtime, deferred.sources, settings).applied(),
            "polling pending step cannot publish");
        executeIntentPreparation(*capture.work);
        require(!pending.retainPrepared(*capture.work), "required step cannot become speculative");
        require(
            !pending.adoptPrepared(*capture.work, deferred.runtime, deferred.sources, settings, 0)
                 .applied(),
            "required step cannot bypass its final transaction check");
        const auto actual =
            pending.finish(*capture.work, deferred.runtime, deferred.sources, settings);
        require(actual.applied() && actual.status == expected.status
                    && actual.admission == expected.admission
                    && actual.forecastSteps == expected.forecastSteps
                    && actual.pairChecks == expected.pairChecks,
                "required step preserves successful forecast and optional refusal fallback");
        sameState(direct.runtime.agents[0].state, deferred.runtime.agents[0].state);
        require(
            !pending.finish(*capture.work, deferred.runtime, deferred.sources, settings).applied()
                && deferred.runtime.commits == 1,
            "required completion cannot publish twice");
    }
}
void requiredStepInvalidation() {
    for (int mutation = 0; mutation < 5; ++mutation) {
        Fixture f;
        MotionIntentAdmission pending, other;
        auto capture = pending.begin(f.runtime, f.sources, {}, false);
        require(bool(capture.work), "required mutation fixture captures");
        executeIntentPreparation(*capture.work);
        if (mutation == 0)
            pending.invalidatePending();
        if (mutation == 1)
            ++f.sources[0].revision;
        if (mutation == 2)
            f.runtime.agents[0].state.position.x += .01F;
        if (mutation == 3) {
            auto replacement = pending.begin(f.runtime, f.sources, {}, false);
            require(bool(replacement.work), "replacement has independent transaction identity");
        }
        auto& target = mutation == 4 ? other : pending;
        const auto result = target.finish(*capture.work, f.runtime, f.sources, {});
        require(result.status == AvoidanceIntentStatus::stale && !result.applied()
                    && f.runtime.commits == 0,
                "stale or foreign required step never publishes");
    }
}
void requiredStepCancellationAndExceptions() {
    for (int phase = 0; phase < 3; ++phase) {
        Fixture f;
        MotionIntentAdmission pending;
        auto flag = std::make_shared<std::atomic_bool>();
        AvoidanceIntentSettings settings;
        settings.execution.cancellationFlag = flag;
        auto capture = pending.begin(f.runtime, f.sources, settings, false);
        require(bool(capture.work), "required cancellation fixture");
        if (phase == 0)
            flag->store(true);
        executeIntentPreparation(*capture.work);
        if (phase == 1)
            flag->store(true);
        if (phase == 2)
            f.runtime.cancelDuringCertificate = flag;
        const auto result = pending.finish(*capture.work, f.runtime, f.sources, {});
        require(!result.applied() && result.status == AvoidanceIntentStatus::interrupted
                    && f.runtime.commits == 0,
                "preparation cancellation remains live through the final physical certificate");
    }
    for (bool fallback : {false, true})
        for (int failure = 1; failure <= 3; ++failure) {
            Fixture f;
            MotionIntentAdmission pending;
            AvoidanceIntentSettings settings;
            if (fallback)
                settings.maximumForecastSteps = 1;
            auto capture = pending.begin(f.runtime, f.sources, settings, false);
            require(bool(capture.work), "required certificate exception fixture");
            executeIntentPreparation(*capture.work);
            f.runtime.publicationException = failure;
            const auto result = pending.finish(*capture.work, f.runtime, f.sources, settings);
            require(
                !result.applied() && f.runtime.commits == 0,
                "a throwing final forecast or reactive certificate never publishes its candidate");
        }
}
} // namespace
int main() {
    try {
        requiredStepEquivalence();
        requiredStepInvalidation();
        requiredStepCancellationAndExceptions();
        initialObservationDoesNotAdvanceHost();
        heartbeatAndEquivalence(false);
        heartbeatAndEquivalence(true);
        pendingCancellationAndLifetime();
        finalReleaseRemainsOnOwner();
        retainedCandidateCancellation();
        exactCaptureQuotas();
        exactSuffixAndStale();
        affinityCancellationAndOwnership();
        std::cout << "Native prepared intent prototype passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
