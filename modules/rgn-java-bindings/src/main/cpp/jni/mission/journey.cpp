// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "robot_peer.h"
#include "payload.h"
#include "../movement/values.h"
#include "../navigation/execution/values.h"
#include "../support/query_context.h"
#include "rgn_internal_jni_mission_NativeJourney.h"
#include "rgn_internal_jni_mission_NativeTrace.h"
#include <array>
#include <bit>

namespace rgn_java::jni::mission {
StandardRobot::StandardRobot(std::shared_ptr<RobotHost> host,
                             JNIEnv& env,
                             rgn::RobotJourney journey,
                             jobject actuation,
                             jlong identity)
    : RobotOwner(std::move(host)), controller(std::move(journey)), body(identity) {
    if (!actuation)
        return;
    Record input(env, actuation);
    work = static_cast<std::uint64_t>(input.wide("work"));
    scratch = size(input.wide("scratchBytes"));
    if (auto limits = optionalValue(env, input.object("sampling", "Ljava/util/Optional;")))
        sampling.emplace(env, limits);
    target.emplace(env,
                   input.object("target", "Lrgn/mission/RobotJourney$Target;"),
                   "rgn/internal/jni/mission/NativeRobotCallbacks",
                   256);
    submit = target->method(
        env,
        "submit",
        "(Lrgn/mission/RobotJourney$Target;Lrgn/internal/jni/navigation/execution/NativeExecution$Command;Lrgn/internal/jni/navigation/execution/NativeExecution$Samples;J)Lrgn/internal/jni/navigation/execution/NativeExecution$Receipt;");
    reconcile = target->method(
        env,
        "reconcile",
        "(Lrgn/mission/RobotJourney$Target;Lrgn/support/Revision;JJ)Lrgn/internal/jni/navigation/execution/NativeExecution$Receipt;");
}
}

namespace {
using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;
using Status = rgn::DecisionStatus;

// Borrow the observation and the target only during this tick. The native
// controller alone chooses between submission and receipt reconciliation.
class JourneyTarget final : public rgn::MovementCommandTarget {
public:
    JourneyTarget(StandardRobot& owner, const rgn::MovementObservation& current)
        : host_(owner.host()), state_(owner), current_(current) {}
    rgn::MovementObservation observe(rgn::MovementBody, rgn::WorkContext&) override {
        return current_;
    }
    rgn::ExecutionReceipt submit(const rgn::MovementCommand& command,
                                 rgn::WorkContext& context) override {
        return deliver(context, [&](JNIEnv& env, jclass type, jobject callback, jlong token) {
            jobject samples = nullptr;
            if (state_.sampling && command.kind() == rgn::MovementCommandKind::advance) {
                auto world = host_.liveWorld();
                samples = navigation::execution::samples(
                    env,
                    world ? &world->value() : nullptr,
                    &command,
                    std::bit_cast<jlong>(command.sequence()),
                    movement::revision(env, command.candidate().sourceRevision()),
                    state_.sampling->get());
                if (Call::current()->failed())
                    throw JavaException{};
            }
            return env.CallStaticObjectMethod(type,
                                              state_.submit,
                                              callback,
                                              navigation::execution::command(env, command),
                                              samples,
                                              token);
        });
    }
    rgn::ExecutionReceipt reconcile(rgn::SourceRevision execution,
                                    std::uint64_t sequence,
                                    rgn::WorkContext& context) override {
        return deliver(context, [&](JNIEnv& env, jclass type, jobject callback, jlong token) {
            return env.CallStaticObjectMethod(type,
                                              state_.reconcile,
                                              callback,
                                              movement::revision(env, execution),
                                              std::bit_cast<jlong>(sequence),
                                              token);
        });
    }

private:
    template <class Operation>
    rgn::ExecutionReceipt deliver(rgn::WorkContext& context, Operation operation) {
        QueryScope scope(context);
        const auto receipt = state_.target->call(
            std::optional<rgn::ExecutionReceipt>{},
            [&](JNIEnv& env, jclass type, jobject callback) {
                return navigation::execution::readReceipt(
                    env, checked(env, operation(env, type, callback, scope.token())));
            });
        if (!receipt)
            throw JavaException{};
        return *receipt;
    }
    RobotHost& host_;
    StandardRobot& state_;
    const rgn::MovementObservation& current_;
};

jobject phaseValue(JNIEnv& env, rgn::RobotJourneyPhase phase) {
    constexpr std::array phases{"PLANNING",
                                "MOVING",
                                "RECONCILING",
                                "STOPPING",
                                "SETTLING",
                                "ARRIVED",
                                "CANCELLED",
                                "FAILED"};
    return enumValue(env,
                     "rgn/mission/RobotJourney$Phase",
                     phases.at(static_cast<std::size_t>(phase)),
                     "Lrgn/mission/RobotJourney$Phase;");
}

jobject
tickResult(JNIEnv& env, const rgn::RobotJourneyStep& value, const rgn::NavigationProblem& problem) {
    navigation::reserveLocals(env);
    auto& call = *Call::current();
    const auto cause = call.cause();
    auto result = construct(
        env,
        "rgn/internal/jni/mission/NativeJourney$Tick",
        "(Lrgn/mission/MissionStatus;Lrgn/mission/RobotJourney$Phase;Lrgn/navigation/execution/MovementExecution$Event;Lrgn/support/Status;Ljava/util/Optional;Ljava/util/Optional;)V",
        mission::status(env, value.status),
        phaseValue(env, value.phase),
        navigation::execution::eventValue(env, value.event),
        navigation::statusValue(env, problem),
        optional(env,
                 value.command ? navigation::execution::command(env, *value.command) : nullptr),
        optional(env, cause));
    call.resultOwnsCause(cause);
    return result;
}
}

namespace {
struct JourneySetup {
    Status status;
    std::unique_ptr<StandardRobot> value;
};
JourneySetup createJourney(JNIEnv* env,
                           jlong owner,
                           jlong body,
                           jobject profile,
                           jobject world,
                           jobject regional,
                           jobject host,
                           jobject destination,
                           jobject options,
                           jlong credits,
                           jlong start,
                           jobject actuation) {
    if (!host)
        return {Status::invalidInput, {}};
    Record input(*env, options);
    Record limits(*env, input.object("robot", "Lrgn/mission/Robot$Limits;"));
    const rgn::RobotJourneyLimits configured{readLimits(*env, limits),
                                             size(input.wide("planBytes")),
                                             size(input.wide("machineBytes")),
                                             size(input.wide("actionBytes"))};
    rgn::RobotBuilder builder(std::bit_cast<std::uint64_t>(owner),
                              {std::bit_cast<std::uint64_t>(body)});
    auto bridge = configureRobot(*env, builder, profile, world, regional, host, limits);
    rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
    rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
    auto result = builder.navigateTo(
        readPayload(*env, destination), configured, context, rgn::MissionTime{start});
    std::unique_ptr<StandardRobot> value;
    if (result.journey)
        value = std::make_unique<StandardRobot>(
            std::move(bridge), *env, std::move(*result.journey), actuation, body);
    return {result.status, std::move(value)};
}
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeJourney_open(JNIEnv* env,
                                                                           jclass,
                                                                           jlong owner,
                                                                           jlong body,
                                                                           jobject profile,
                                                                           jobject world,
                                                                           jobject regional,
                                                                           jobject host,
                                                                           jobject destination,
                                                                           jobject options,
                                                                           jlong credits,
                                                                           jlong start,
                                                                           jobject actuation) {
    return invoke<jobject>(*env, [&] {
        auto result = createJourney(env,
                                    owner,
                                    body,
                                    profile,
                                    world,
                                    regional,
                                    host,
                                    destination,
                                    options,
                                    credits,
                                    start,
                                    actuation);
        return openRobot(*env, result.status, std::move(result.value), RobotApi::journey);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeTrace_replay(JNIEnv* env,
                                                                           jclass,
                                                                           jlong owner,
                                                                           jlong body,
                                                                           jobject profile,
                                                                           jobject world,
                                                                           jobject regional,
                                                                           jobject host,
                                                                           jobject destination,
                                                                           jobject options,
                                                                           jlong credits,
                                                                           jlong start,
                                                                           jobject input) {
    return invoke<jobject>(*env, [&] {
        // This isolated owner is never published. The simulation has no target,
        // so early termination cannot abandon a physical control lease.
        auto result = createJourney(env,
                                    owner,
                                    body,
                                    profile,
                                    world,
                                    regional,
                                    host,
                                    destination,
                                    options,
                                    credits,
                                    start,
                                    nullptr);
        return replayJourney(*env, result.value.get(), result.status, body, input);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeJourney_tickValue(JNIEnv* env,
                                                                                jclass,
                                                                                jlong handle,
                                                                                jlong now,
                                                                                jobject observation,
                                                                                jdouble step,
                                                                                jlong credits,
                                                                                jobject neighbors,
                                                                                jlong maximumBytes,
                                                                                jbyteArray events) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        auto& state = owner.standard();
        auto& journey = state.controller;
        if (events && !state.recording)
            throw std::logic_error("Start trace recording before passing events");
        state.started = true;
        bool recorded = false;
        owner.host().begin();
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        rgn::RobotJourneyStep result{Status::ready, journey.phase(), {}};
        result.status = withAvoidance(env, neighbors, maximumBytes, work, [&](const auto* input) {
            const auto current = movement::readObservation(*env, observation);
            const rgn::MissionTime time{now};
            auto* trace = state.recording.get();
            const auto payload = trace ? trace->events(*env, events) : std::span<const std::byte>{};
            if (state.target) {
                rgn::WorkBudget grant(state.work);
                rgn::QuotaResource scratch(state.scratch, *std::pmr::new_delete_resource());
                rgn::WorkContext physical{grant, scratch};
                JourneyTarget target(state, current);
                result = trace
                             ? journey.tick(time,
                                            current,
                                            step,
                                            context,
                                            target,
                                            physical,
                                            trace->writer,
                                            payload,
                                            input)
                             : journey.tick(time, current, step, context, target, physical, input);
            } else {
                const auto available = work.limit() - work.used();
                result = journey.tick(time, current, step, context, input);
                if (trace)
                    trace->writer.tick(
                        {time, current, step, available, payload}, result, journey.problem());
            }
            recorded = trace != nullptr;
            return result.status;
        });
        if (state.recording && !recorded)
            state.recording->writer.missing();
        owner.host().releaseFollowingInput();
        return tickResult(*env, result, journey.problem());
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeJourney_cancelValue(JNIEnv* env,
                                                                               jclass,
                                                                               jlong handle) {
    invoke<jboolean>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle).standard();
        owner.started = true;
        owner.controller.cancel();
        return JNI_TRUE;
    });
}

JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_mission_NativeJourney_finishedValue(JNIEnv* env,
                                                                                     jclass,
                                                                                     jlong handle) {
    return invoke<jboolean>(*env, [&] {
        return peer<RobotOwner>(handle).standard().controller.finished() ? JNI_TRUE : JNI_FALSE;
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeJourney_phaseValue(JNIEnv* env,
                                                                                 jclass,
                                                                                 jlong handle) {
    return invoke<jobject>(*env, [&] {
        return phaseValue(*env, peer<RobotOwner>(handle).standard().controller.phase());
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeJourney_failureValue(JNIEnv* env,
                                                                                   jclass,
                                                                                   jlong handle) {
    return invoke<jobject>(*env, [&] {
        return mission::status(*env, peer<RobotOwner>(handle).standard().controller.failure());
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeJourney_destroyValue(JNIEnv* env,
                                                                                jclass,
                                                                                jlong handle) {
    invoke<jboolean>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        if (!owner.standard().controller.finished())
            throw std::logic_error("Settle the journey before closing");
        delete &owner;
        return JNI_TRUE;
    });
}
