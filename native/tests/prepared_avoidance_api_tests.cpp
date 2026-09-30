
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/framework/memory/retained_memory_budget.h>
#include <beyond_the_stars/native_api.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <beyond_the_stars/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/execution/native_api_execution_control.h> // IWYU pragma: keep (opaque handle definitions)
#include <beyond_the_stars/ffi/motion/avoidance/native_api_avoidance_access.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/avoidance_settings.h>
#include <beyond_the_stars/motion/avoidance/context_steering.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint_execution.h>

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <future>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Support final : public TrajectoryConstraint, public ConcurrentTrajectoryQueries {
public:
    const std::thread::id owner{std::this_thread::get_id()};
    mutable std::mutex mutex;
    mutable std::condition_variable condition;
    mutable bool entered{}, released{};
    bool block{}, concurrent{true};
    std::atomic_uint64_t revision{1};
    bool concurrentTrajectoryQueries() const noexcept override {
        return concurrent;
    }
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 91, revision.load()};
    }
    bool contains(Vec3 p) const override {
        return p.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        if (block && std::this_thread::get_id() != owner) {
            std::unique_lock lock(mutex);
            entered = true;
            condition.notify_all();
            condition.wait(lock, [&] { return released; });
        }
        return a.finite() && b.finite() && radius >= 0;
    }
    void release() {
        std::lock_guard lock(mutex);
        released = true;
        condition.notify_all();
    }
};
struct Fixture {
    std::shared_ptr<Support> support{std::make_shared<Support>()};
    NavigationAgentProfile profile;
    BtsMovementController controller;
    BtsAvoidanceSystem system{LocalAvoidanceSystem{}};
    BtsAvoidanceMotionIntent source = BTS_AVOIDANCE_MOTION_INTENT_INIT;
    BtsAvoidanceIntentSettings settings = BTS_AVOIDANCE_INTENT_SETTINGS_INIT;
    BtsAvoidanceIntentInfo info = BTS_AVOIDANCE_INTENT_INFO_INIT;
    Fixture() {
        profile.radius = .2F;
        profile.height = .4F;
        profile.maximumSpeed = 2;
        profile.maximumAcceleration = profile.maximumDeceleration = 8;
        profile.maximumJerk = 64;
        controller.value = std::make_unique<MovementController>(profile);
        Path path;
        path.points = {{{0, 0, 0}}, {{3, 0, 0}}};
        require(controller.value->setMotionPlan(
                    MotionPlan::buildConstrained(path, support, profile.radius)),
                "fixture plan");
        AvoidanceAgentSettings agent;
        agent.radius = profile.radius;
        agent.maximumSpeed = profile.maximumSpeed;
        auto id = solver().addAgent({}, agent);
        require(id.has_value(), "fixture agent");
        source.agent = *id;
        source.controller = &controller;
        source.revision = 1;
        require(solver().observeMotion(
                    *id, profile, {}, AvoidanceMotionSettings{}.support(support, profile.radius)),
                "physical observation");
        const auto command = controller.value->update({}, 1.F / 60.F);
        require(command.valid && solver().setPreferredVelocity(*id, command.desiredVelocity),
                "initial command");
    }
    LocalAvoidanceSystem& solver() {
        return std::get<LocalAvoidanceSystem>(system.value);
    }
    MovementState state() {
        return *solver().motionState(source.agent);
    }
    BtsPreparedAvoidanceIntents* capture(uint32_t thread = BTS_AVOIDANCE_INTENT_EXECUTION_OWNER) {
        BtsPreparedAvoidanceIntents* work{};
        require(bts_avoidance_capture_intents(&system,
                                              &source,
                                              1,
                                              &settings,
                                              BTS_AVOIDANCE_INTENT_CAPTURE_PREPARED_COMMAND,
                                              thread,
                                              &work,
                                              &info)
                    == BTS_NAVIGATION_SUCCESS,
                "capture transport");
        require(work && info.status == BTS_AVOIDANCE_INTENT_SUCCESS, "capture accepted");
        return work;
    }
};
bool same(const MovementState& a, const MovementState& b) {
    return a.position == b.position && a.velocity == b.velocity && a.acceleration == b.acceleration
           && a.support == b.support;
}
void forecastStrategies() {
    for (const bool legacy : {false, true}) {
        Fixture f;
        f.settings.forecast_algorithm = legacy ? 99 : BTS_AVOIDANCE_FORECAST_STOPPING;
        if (legacy)
            f.settings.struct_size = offsetof(BtsAvoidanceIntentSettings, forecast_algorithm);
        auto* work = f.capture();
        require(bts_prepared_avoidance_intents_execute(work) == BTS_NAVIGATION_SUCCESS,
                "C forecast strategy executes");
        uint32_t ready{};
        require(bts_prepared_avoidance_intents_info(work, &ready, &f.info) == BTS_NAVIGATION_SUCCESS
                    && ready && f.info.status == BTS_AVOIDANCE_INTENT_SUCCESS,
                "new stopping strategy and old destination layout are both supported");
        require(bts_prepared_avoidance_intents_destroy(work) == BTS_NAVIGATION_SUCCESS,
                "strategy preparation releases its owner");
    }
    Fixture f;
    f.settings.forecast_algorithm = 99;
    require(bts_avoidance_step_intents(&f.system, &f.source, 1, &f.settings, &f.info)
                == BTS_NAVIGATION_INVALID_ARGUMENT,
            "C rejects an unknown strategy rather than silently selecting a fallback");
}
void lifecycle() {
    Fixture f;
    const auto before = f.state();
    auto* work = f.capture(BTS_AVOIDANCE_INTENT_EXECUTION_WORKER);
    require(same(before, f.state()), "capture publishes nothing");
    uint32_t ready = 99;
    f.info.agent = 987;
    require(bts_prepared_avoidance_intents_info(work, &ready, &f.info) == BTS_NAVIGATION_SUCCESS
                && !ready && f.info.agent == 987,
            "pending preserves diagnostic");
    auto wrong = std::async(std::launch::async,
                            [&] { return bts_prepared_avoidance_intents_destroy(work); });
    require(wrong.get() == BTS_NAVIGATION_INVALID_ARGUMENT, "wrong owner preserves handle");
    f.support->block = true;
    auto running = std::async(std::launch::async,
                              [&] { return bts_prepared_avoidance_intents_execute(work); });
    bool entered{};
    {
        std::unique_lock lock(f.support->mutex);
        entered = f.support->condition.wait_for(
            lock, std::chrono::seconds(2), [&] { return f.support->entered; });
    }
    if (!entered) {
        f.support->release();
        (void)running.get();
        (void)bts_prepared_avoidance_intents_destroy(work);
        throw std::runtime_error("worker did not enter retained support");
    }
    const auto refused = bts_prepared_avoidance_intents_destroy(work);
    const auto doubleExecute = bts_prepared_avoidance_intents_execute(work);
    const auto pending = bts_prepared_avoidance_intents_info(work, &ready, &f.info);
    f.support->release();
    const auto completed = running.get();
    require(entered && refused == BTS_NAVIGATION_NOT_READY
                && doubleExecute == BTS_NAVIGATION_NOT_READY,
            "active execution cannot retire or run twice");
    require(pending == BTS_NAVIGATION_SUCCESS && !ready && completed == BTS_NAVIGATION_SUCCESS,
            "pending polling remains responsive");
    require(bts_prepared_avoidance_intents_info(work, &ready, &f.info) == BTS_NAVIGATION_SUCCESS
                && ready && f.info.status == BTS_AVOIDANCE_INTENT_SUCCESS,
            "completed diagnostic");
    require(same(before, f.state()), "worker publishes nothing");
    require(
        bts_avoidance_admit_prepared_intents(&f.system, work, &f.source, 1, &f.settings, 0, &f.info)
                == BTS_NAVIGATION_SUCCESS
            && f.info.admission == BTS_AVOIDANCE_ADMISSION_FORECAST,
        "prepared physical admission");
    require(f.state().position != before.position, "admission executes one step");
    require(bts_prepared_avoidance_intents_execute(work) == BTS_NAVIGATION_SUCCESS,
            "completed execution is one shot");
    require(bts_prepared_avoidance_intents_destroy(work) == BTS_NAVIGATION_SUCCESS,
            "owner cleanup after refused close");
    require(bts_prepared_avoidance_intents_destroy(nullptr) == BTS_NAVIGATION_SUCCESS,
            "null cleanup");
}
void quotasAndValidation() {
    Fixture f;
    BtsPreparedAvoidanceIntents* work{};
    // NOLINTNEXTLINE(performance-no-int-to-ptr)
    const auto* poison = reinterpret_cast<const BtsAvoidanceMotionIntent*>(std::uintptr_t{1});
    require(bts_avoidance_capture_intents(
                &f.system, poison, f.settings.maximum_agents + 1, &f.settings, 0, 0, &work, &f.info)
                    == BTS_NAVIGATION_SUCCESS
                && !work && f.info.status == BTS_AVOIDANCE_INTENT_BUDGET_EXHAUSTED,
            "quota precedes array access");
    require(
        bts_avoidance_capture_intents(&f.system, &f.source, 1, &f.settings, 2, 0, &work, &f.info)
            == BTS_NAVIGATION_INVALID_ARGUMENT,
        "invalid capture phase");
    BtsRetainedBudget budget{std::make_shared<RetainedMemoryBudget>(1)};
    BtsExecutionControl control = BTS_EXECUTION_CONTROL_INIT;
    control.memory_budget = &budget;
    f.settings.execution = &control;
    require(
        bts_avoidance_capture_intents(&f.system, &f.source, 1, &f.settings, 0, 0, &work, &f.info)
                == BTS_NAVIGATION_SUCCESS
            && !work && f.info.status == BTS_AVOIDANCE_INTENT_BUDGET_EXHAUSTED
            && budget.value->used() == 0,
        "failed shared admission releases scratch");
    budget.value = std::make_shared<RetainedMemoryBudget>(4U * 1024U * 1024U);
    work = f.capture();
    require(budget.value->used() > 0, "prepared owners remain charged");
    require(bts_prepared_avoidance_intents_destroy(work) == BTS_NAVIGATION_SUCCESS
                && budget.value->used() == 0,
            "unexecuted retirement releases all leases");
    f.settings.execution = nullptr;
    f.support->concurrent = false;
    work = nullptr;
    require(
        bts_avoidance_capture_intents(&f.system, &f.source, 1, &f.settings, 0, 1, &work, &f.info)
                == BTS_NAVIGATION_SUCCESS
            && !work && f.info.status == BTS_AVOIDANCE_INTENT_UNSUPPORTED_CAPABILITY,
        "unsupported worker oracle explicit");
    BtsAvoidanceSystem unsupported{ContextSteeringSystem{}};
    require(
        bts_avoidance_capture_intents(&unsupported, &f.source, 1, &f.settings, 0, 0, &work, &f.info)
                == BTS_NAVIGATION_SUCCESS
            && !work && f.info.status == BTS_AVOIDANCE_INTENT_UNSUPPORTED_CAPABILITY,
        "optional preparation capability");
}
void retainedAndInterrupted() {
    Fixture f;
    auto* work = f.capture();
    require(bts_prepared_avoidance_intents_execute(work) == BTS_NAVIGATION_SUCCESS,
            "owner execute");
    uint32_t retained{};
    require(bts_avoidance_retain_prepared_intents(&f.system, work, &retained)
                    == BTS_NAVIGATION_SUCCESS
                && retained,
            "retain candidate");
    const auto before = f.state();
    require(bts_prepared_avoidance_intents_destroy(work) == BTS_NAVIGATION_SUCCESS,
            "retained cache owns snapshots");
    require(same(before, f.state()), "retain never publishes physical step");
    require(bts_avoidance_step_intents(&f.system, &f.source, 1, &f.settings, &f.info)
                    == BTS_NAVIGATION_SUCCESS
                && f.info.admission != BTS_AVOIDANCE_ADMISSION_NONE,
            "ordinary step after retain");
    Fixture stale;
    work = stale.capture();
    require(bts_prepared_avoidance_intents_execute(work) == BTS_NAVIGATION_SUCCESS,
            "stale execute");
    ++stale.support->revision;
    const auto old = stale.state();
    require(bts_avoidance_admit_prepared_intents(
                &stale.system, work, &stale.source, 1, &stale.settings, 0, &stale.info)
                    == BTS_NAVIGATION_SUCCESS
                && stale.info.admission == BTS_AVOIDANCE_ADMISSION_NONE && same(old, stale.state()),
            "stale support refuses publication");
    require(bts_prepared_avoidance_intents_destroy(work) == BTS_NAVIGATION_SUCCESS,
            "stale cleanup");
    Fixture cancelled;
    BtsCancellationToken token{std::make_shared<std::atomic_bool>(false)};
    BtsExecutionControl control = BTS_EXECUTION_CONTROL_INIT;
    control.cancellation = &token;
    cancelled.settings.execution = &control;
    work = cancelled.capture();
    token.value->store(true);
    require(bts_prepared_avoidance_intents_execute(work) == BTS_NAVIGATION_SUCCESS,
            "cancelled worker transport");
    uint32_t ready{};
    require(bts_prepared_avoidance_intents_info(work, &ready, &cancelled.info)
                    == BTS_NAVIGATION_SUCCESS
                && ready && cancelled.info.status == BTS_AVOIDANCE_INTENT_INTERRUPTED,
            "typed interruption");
    require(bts_prepared_avoidance_intents_destroy(work) == BTS_NAVIGATION_SUCCESS,
            "cancelled cleanup");
}
void deferredStepTransport() {
    {
        Fixture f;
        BtsPreparedAvoidanceIntents* work{};
        require(bts_avoidance_begin_intent_step(&f.system,
                                                &f.source,
                                                1,
                                                &f.settings,
                                                BTS_AVOIDANCE_INTENT_EXECUTION_OWNER,
                                                &work,
                                                &f.info)
                        == BTS_NAVIGATION_SUCCESS
                    && !work && f.info.admission == BTS_AVOIDANCE_ADMISSION_REACTIVE
                    && f.state().position != Vec3{},
                "unopposed step completes without a job");
    }
    for (int mutation = 0; mutation < 7; ++mutation) {
        Fixture f;
        AvoidanceAgentSettings obstacle;
        obstacle.radius = .2F;
        obstacle.maximumSpeed = 0;
        const auto occupied = f.solver().addAgent({}, obstacle);
        require(bool(occupied), "overlapping stationary occupation forces cold recovery");
        BtsAvoidanceMotionIntent stationary = BTS_AVOIDANCE_MOTION_INTENT_INIT;
        stationary.agent = *occupied;
        const std::array sources{f.source, stationary};
        const auto before = f.state();
        BtsPreparedAvoidanceIntents* work{};
        require(bts_avoidance_begin_intent_step(&f.system,
                                                sources.data(),
                                                sources.size(),
                                                &f.settings,
                                                BTS_AVOIDANCE_INTENT_EXECUTION_WORKER,
                                                &work,
                                                &f.info)
                        == BTS_NAVIGATION_SUCCESS
                    && work && f.info.admission == BTS_AVOIDANCE_ADMISSION_NONE
                    && same(before, f.state()),
                "cold step owns work without publishing a body");
        require(bts_prepared_avoidance_intents_execute(work) == BTS_NAVIGATION_SUCCESS,
                "required work shares preparation execution");
        switch (mutation) {
            case 1:
                require(f.solver().setPreferredVelocity(
                            f.source.agent, *f.solver().preferredVelocity(f.source.agent)),
                        "same preference mutation");
                break;
            case 2:
                require(f.solver().setPosition(f.source.agent, before.position),
                        "same position mutation");
                break;
            case 3:
                require(f.solver().setShape(f.source.agent, NavigationShape::sphere(.2F)),
                        "same shape mutation");
                break;
            case 4:
                require(f.solver().observeMotion(f.source.agent, before), "observation mutation");
                break;
            case 5:
                require(f.solver().clearMotion(f.source.agent), "physical mode removal");
                break;
            case 6:
                require(f.solver().removeAgent(*occupied), "membership mutation");
                break;
            default:
                break;
        }
        require(bts_avoidance_finish_intent_step(
                    &f.system, work, sources.data(), sources.size(), &f.settings, &f.info)
                        == BTS_NAVIGATION_SUCCESS
                    && f.info.admission == BTS_AVOIDANCE_ADMISSION_NONE,
                "infeasible or invalidated required work never publishes");
        require(mutation == 0 || f.info.status == BTS_AVOIDANCE_INTENT_STALE,
                "every successful public mutation invalidates the exact ticket");
        require(bts_prepared_avoidance_intents_destroy(work) == BTS_NAVIGATION_SUCCESS,
                "required handle retains the existing owner destruction contract");
    }
}
} // namespace
int main() {
    try {
        forecastStrategies();
        deferredStepTransport();
        lifecycle();
        quotasAndValidation();
        retainedAndInterrupted();
        std::cout << "Prepared avoidance C transport lifecycle, quotas, publication and "
                     "interruption passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
