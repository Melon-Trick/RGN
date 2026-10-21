
#include <rgn/engine/navigation_engine.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/native_api.h>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif
#include <rgn/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/execution/native_api_execution_control.h> // IWYU pragma: keep (opaque handle definitions)
#include <rgn/ffi/motion/avoidance/native_api_avoidance_access.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/avoidance/avoidance_settings.h>
#include <rgn/motion/avoidance/context_steering.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_shape.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_constraint_execution.h>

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
using namespace rgn;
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
    RgnMovementController controller;
    RgnAvoidanceSystem system{LocalAvoidanceSystem{}};
    RgnAvoidanceMotionIntent source = RGN_AVOIDANCE_MOTION_INTENT_INIT;
    RgnAvoidanceIntentSettings settings = RGN_AVOIDANCE_INTENT_SETTINGS_INIT;
    RgnAvoidanceIntentInfo info = RGN_AVOIDANCE_INTENT_INFO_INIT;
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
    RgnPreparedAvoidanceIntents* capture(uint32_t thread = RGN_AVOIDANCE_INTENT_EXECUTION_OWNER) {
        RgnPreparedAvoidanceIntents* work{};
        require(rgn_avoidance_capture_intents(&system,
                                              &source,
                                              1,
                                              &settings,
                                              RGN_AVOIDANCE_INTENT_CAPTURE_PREPARED_COMMAND,
                                              thread,
                                              &work,
                                              &info)
                    == RGN_NAVIGATION_SUCCESS,
                "capture transport");
        require(work && info.status == RGN_AVOIDANCE_INTENT_SUCCESS, "capture accepted");
        return work;
    }
};
bool same(const MovementState& a, const MovementState& b) {
    return a.position == b.position && a.velocity == b.velocity && a.acceleration == b.acceleration
           && a.support == b.support;
}
void correctedInitialAdmission() {
    for (const bool changedPreference : {false, true}) {
        Fixture f;
        f.settings.forecast_algorithm = RGN_AVOIDANCE_FORECAST_STOPPING;
        AvoidanceAgentSettings fixedSettings;
        fixedSettings.radius = f.profile.radius;
        fixedSettings.maximumSpeed = 0;
        const Vec3 fixedPosition{f.profile.radius * 2 + .0001F, 0, 0};
        const auto fixed = f.solver().addAgent(fixedPosition, fixedSettings);
        require(fixed.has_value(), "stationary neighbour registration");
        MovementState fixedState;
        fixedState.position = fixedPosition;
        require(f.solver().observeMotion(*fixed, f.profile, fixedState),
                "stationary neighbour observation");
        RgnAvoidanceMotionIntent fixedIntent = RGN_AVOIDANCE_MOTION_INTENT_INIT;
        fixedIntent.agent = *fixed;
        fixedIntent.revision = 1;
        const std::array sources{f.source, fixedIntent};
        RgnPreparedAvoidanceIntents* raw{};
        require(rgn_avoidance_capture_intents(&f.system,
                                              sources.data(),
                                              sources.size(),
                                              &f.settings,
                                              RGN_AVOIDANCE_INTENT_CAPTURE_PREPARED_COMMAND,
                                              RGN_AVOIDANCE_INTENT_EXECUTION_OWNER,
                                              &raw,
                                              &f.info)
                        == RGN_NAVIGATION_SUCCESS
                    && raw,
                "C captures a corrected group forecast");
        std::unique_ptr<RgnPreparedAvoidanceIntents,
                        decltype(&rgn_prepared_avoidance_intents_destroy)>
            work(raw, &rgn_prepared_avoidance_intents_destroy);
        require(rgn_prepared_avoidance_intents_execute(raw) == RGN_NAVIGATION_SUCCESS,
                "C executes the isolated correction");
        uint32_t ready{};
        require(rgn_prepared_avoidance_intents_info(raw, &ready, &f.info) == RGN_NAVIGATION_SUCCESS
                    && ready && f.info.status == RGN_AVOIDANCE_INTENT_SUCCESS,
                "C forecast succeeds before admission");
        const auto requested = *f.solver().preferredVelocity(f.source.agent);
        const auto before = f.state();
        if (changedPreference)
            require(f.solver().setPreferredVelocity(f.source.agent, {}), "mutated C input");
        require(rgn_avoidance_admit_prepared_intents(
                    &f.system, raw, sources.data(), sources.size(), &f.settings, 0, &f.info)
                    == RGN_NAVIGATION_SUCCESS,
                "C admission transport");
        if (changedPreference)
            require(f.info.admission == RGN_AVOIDANCE_ADMISSION_NONE
                        && f.info.status == RGN_AVOIDANCE_INTENT_STALE && same(before, f.state()),
                    "C source preference mutation remains stale");
        else
            require(f.info.admission == RGN_AVOIDANCE_ADMISSION_FORECAST
                        && f.state().velocity != requested,
                    "C admits the certified correction");
        require(same(*f.solver().motionState(*fixed), fixedState), "C fixed neighbour never moves");
    }
    std::cout << "c_corrected_initial_admissions=2\n";
}
void forecastStrategies() {
    for (const bool legacy : {false, true}) {
        Fixture f;
        f.settings.forecast_algorithm = legacy ? 99 : RGN_AVOIDANCE_FORECAST_STOPPING;
        if (legacy)
            f.settings.struct_size = offsetof(RgnAvoidanceIntentSettings, forecast_algorithm);
        auto* work = f.capture();
        require(rgn_prepared_avoidance_intents_execute(work) == RGN_NAVIGATION_SUCCESS,
                "C forecast strategy executes");
        uint32_t ready{};
        require(rgn_prepared_avoidance_intents_info(work, &ready, &f.info) == RGN_NAVIGATION_SUCCESS
                    && ready && f.info.status == RGN_AVOIDANCE_INTENT_SUCCESS,
                "new stopping strategy and old destination layout are both supported");
        require(rgn_prepared_avoidance_intents_destroy(work) == RGN_NAVIGATION_SUCCESS,
                "strategy preparation releases its owner");
    }
    Fixture f;
    f.settings.forecast_algorithm = 99;
    require(rgn_avoidance_step_intents(&f.system, &f.source, 1, &f.settings, &f.info)
                == RGN_NAVIGATION_INVALID_ARGUMENT,
            "C rejects an unknown strategy rather than silently selecting a fallback");
}
void lifecycle() {
    Fixture f;
    const auto before = f.state();
    auto* work = f.capture(RGN_AVOIDANCE_INTENT_EXECUTION_WORKER);
    require(same(before, f.state()), "capture publishes nothing");
    uint32_t ready = 99;
    f.info.agent = 987;
    require(rgn_prepared_avoidance_intents_info(work, &ready, &f.info) == RGN_NAVIGATION_SUCCESS
                && !ready && f.info.agent == 987,
            "pending preserves diagnostic");
    auto wrong = std::async(std::launch::async,
                            [&] { return rgn_prepared_avoidance_intents_destroy(work); });
    require(wrong.get() == RGN_NAVIGATION_INVALID_ARGUMENT, "wrong owner preserves handle");
    f.support->block = true;
    auto running = std::async(std::launch::async,
                              [&] { return rgn_prepared_avoidance_intents_execute(work); });
    bool entered{};
    {
        std::unique_lock lock(f.support->mutex);
        entered = f.support->condition.wait_for(
            lock, std::chrono::seconds(2), [&] { return f.support->entered; });
    }
    if (!entered) {
        f.support->release();
        (void)running.get();
        (void)rgn_prepared_avoidance_intents_destroy(work);
        throw std::runtime_error("worker did not enter retained support");
    }
    const auto refused = rgn_prepared_avoidance_intents_destroy(work);
    const auto doubleExecute = rgn_prepared_avoidance_intents_execute(work);
    const auto pending = rgn_prepared_avoidance_intents_info(work, &ready, &f.info);
    f.support->release();
    const auto completed = running.get();
    require(entered && refused == RGN_NAVIGATION_NOT_READY
                && doubleExecute == RGN_NAVIGATION_NOT_READY,
            "active execution cannot retire or run twice");
    require(pending == RGN_NAVIGATION_SUCCESS && !ready && completed == RGN_NAVIGATION_SUCCESS,
            "pending polling remains responsive");
    require(rgn_prepared_avoidance_intents_info(work, &ready, &f.info) == RGN_NAVIGATION_SUCCESS
                && ready && f.info.status == RGN_AVOIDANCE_INTENT_SUCCESS,
            "completed diagnostic");
    require(same(before, f.state()), "worker publishes nothing");
    require(
        rgn_avoidance_admit_prepared_intents(&f.system, work, &f.source, 1, &f.settings, 0, &f.info)
                == RGN_NAVIGATION_SUCCESS
            && f.info.admission == RGN_AVOIDANCE_ADMISSION_FORECAST,
        "prepared physical admission");
    require(f.state().position != before.position, "admission executes one step");
    require(rgn_prepared_avoidance_intents_execute(work) == RGN_NAVIGATION_SUCCESS,
            "completed execution is one shot");
    require(rgn_prepared_avoidance_intents_destroy(work) == RGN_NAVIGATION_SUCCESS,
            "owner cleanup after refused close");
    require(rgn_prepared_avoidance_intents_destroy(nullptr) == RGN_NAVIGATION_SUCCESS,
            "null cleanup");
}
void quotasAndValidation() {
    Fixture f;
    RgnPreparedAvoidanceIntents* work{};
    // NOLINTNEXTLINE(performance-no-int-to-ptr)
    const auto* poison = reinterpret_cast<const RgnAvoidanceMotionIntent*>(std::uintptr_t{1});
    require(rgn_avoidance_capture_intents(
                &f.system, poison, f.settings.maximum_agents + 1, &f.settings, 0, 0, &work, &f.info)
                    == RGN_NAVIGATION_SUCCESS
                && !work && f.info.status == RGN_AVOIDANCE_INTENT_BUDGET_EXHAUSTED,
            "quota precedes array access");
    require(
        rgn_avoidance_capture_intents(&f.system, &f.source, 1, &f.settings, 2, 0, &work, &f.info)
            == RGN_NAVIGATION_INVALID_ARGUMENT,
        "invalid capture phase");
    RgnRetainedBudget budget{std::make_shared<RetainedMemoryBudget>(1)};
    RgnExecutionControl control = RGN_EXECUTION_CONTROL_INIT;
    control.memory_budget = &budget;
    f.settings.execution = &control;
    require(
        rgn_avoidance_capture_intents(&f.system, &f.source, 1, &f.settings, 0, 0, &work, &f.info)
                == RGN_NAVIGATION_SUCCESS
            && !work && f.info.status == RGN_AVOIDANCE_INTENT_BUDGET_EXHAUSTED
            && budget.value->used() == 0,
        "failed shared admission releases scratch");
    budget.value = std::make_shared<RetainedMemoryBudget>(4U * 1024U * 1024U);
    work = f.capture();
    require(budget.value->used() > 0, "prepared owners remain charged");
    require(rgn_prepared_avoidance_intents_destroy(work) == RGN_NAVIGATION_SUCCESS
                && budget.value->used() == 0,
            "unexecuted retirement releases all leases");
    f.settings.execution = nullptr;
    f.support->concurrent = false;
    work = nullptr;
    require(
        rgn_avoidance_capture_intents(&f.system, &f.source, 1, &f.settings, 0, 1, &work, &f.info)
                == RGN_NAVIGATION_SUCCESS
            && !work && f.info.status == RGN_AVOIDANCE_INTENT_UNSUPPORTED_CAPABILITY,
        "unsupported worker oracle explicit");
    RgnAvoidanceSystem unsupported{ContextSteeringSystem{}};
    require(
        rgn_avoidance_capture_intents(&unsupported, &f.source, 1, &f.settings, 0, 0, &work, &f.info)
                == RGN_NAVIGATION_SUCCESS
            && !work && f.info.status == RGN_AVOIDANCE_INTENT_UNSUPPORTED_CAPABILITY,
        "optional preparation capability");
}
void retainedAndInterrupted() {
    Fixture f;
    auto* work = f.capture();
    require(rgn_prepared_avoidance_intents_execute(work) == RGN_NAVIGATION_SUCCESS,
            "owner execute");
    uint32_t retained{};
    require(rgn_avoidance_retain_prepared_intents(&f.system, work, &retained)
                    == RGN_NAVIGATION_SUCCESS
                && retained,
            "retain candidate");
    const auto before = f.state();
    require(rgn_prepared_avoidance_intents_destroy(work) == RGN_NAVIGATION_SUCCESS,
            "retained cache owns snapshots");
    require(same(before, f.state()), "retain never publishes physical step");
    require(rgn_avoidance_step_intents(&f.system, &f.source, 1, &f.settings, &f.info)
                    == RGN_NAVIGATION_SUCCESS
                && f.info.admission != RGN_AVOIDANCE_ADMISSION_NONE,
            "ordinary step after retain");
    Fixture stale;
    work = stale.capture();
    require(rgn_prepared_avoidance_intents_execute(work) == RGN_NAVIGATION_SUCCESS,
            "stale execute");
    ++stale.support->revision;
    const auto old = stale.state();
    require(rgn_avoidance_admit_prepared_intents(
                &stale.system, work, &stale.source, 1, &stale.settings, 0, &stale.info)
                    == RGN_NAVIGATION_SUCCESS
                && stale.info.admission == RGN_AVOIDANCE_ADMISSION_NONE && same(old, stale.state()),
            "stale support refuses publication");
    require(rgn_prepared_avoidance_intents_destroy(work) == RGN_NAVIGATION_SUCCESS,
            "stale cleanup");
    Fixture cancelled;
    RgnCancellationToken token{std::make_shared<std::atomic_bool>(false)};
    RgnExecutionControl control = RGN_EXECUTION_CONTROL_INIT;
    control.cancellation = &token;
    cancelled.settings.execution = &control;
    work = cancelled.capture();
    token.value->store(true);
    require(rgn_prepared_avoidance_intents_execute(work) == RGN_NAVIGATION_SUCCESS,
            "cancelled worker transport");
    uint32_t ready{};
    require(rgn_prepared_avoidance_intents_info(work, &ready, &cancelled.info)
                    == RGN_NAVIGATION_SUCCESS
                && ready && cancelled.info.status == RGN_AVOIDANCE_INTENT_INTERRUPTED,
            "typed interruption");
    require(rgn_prepared_avoidance_intents_destroy(work) == RGN_NAVIGATION_SUCCESS,
            "cancelled cleanup");
}
void deferredStepTransport() {
    {
        Fixture f;
        RgnPreparedAvoidanceIntents* work{};
        require(rgn_avoidance_begin_intent_step(&f.system,
                                                &f.source,
                                                1,
                                                &f.settings,
                                                RGN_AVOIDANCE_INTENT_EXECUTION_OWNER,
                                                &work,
                                                &f.info)
                        == RGN_NAVIGATION_SUCCESS
                    && !work && f.info.admission == RGN_AVOIDANCE_ADMISSION_REACTIVE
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
        RgnAvoidanceMotionIntent stationary = RGN_AVOIDANCE_MOTION_INTENT_INIT;
        stationary.agent = *occupied;
        const std::array sources{f.source, stationary};
        const auto before = f.state();
        RgnPreparedAvoidanceIntents* work{};
        require(rgn_avoidance_begin_intent_step(&f.system,
                                                sources.data(),
                                                sources.size(),
                                                &f.settings,
                                                RGN_AVOIDANCE_INTENT_EXECUTION_WORKER,
                                                &work,
                                                &f.info)
                        == RGN_NAVIGATION_SUCCESS
                    && work && f.info.admission == RGN_AVOIDANCE_ADMISSION_NONE
                    && same(before, f.state()),
                "cold step owns work without publishing a body");
        require(rgn_prepared_avoidance_intents_execute(work) == RGN_NAVIGATION_SUCCESS,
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
        require(rgn_avoidance_finish_intent_step(
                    &f.system, work, sources.data(), sources.size(), &f.settings, &f.info)
                        == RGN_NAVIGATION_SUCCESS
                    && f.info.admission == RGN_AVOIDANCE_ADMISSION_NONE,
                "infeasible or invalidated required work never publishes");
        require(mutation == 0 || f.info.status == RGN_AVOIDANCE_INTENT_STALE,
                "every successful public mutation invalidates the exact ticket");
        require(rgn_prepared_avoidance_intents_destroy(work) == RGN_NAVIGATION_SUCCESS,
                "required handle retains the existing owner destruction contract");
    }
}
} // namespace
int main() {
    try {
        forecastStrategies();
        correctedInitialAdmission();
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
