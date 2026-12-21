// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "robot_peer.h"
#include "robot_values.h"
#include "payload.h"
#include "../support/optional_long.h"
#include "../navigation/context/context.h"
#include "../navigation/search/registry.h"
#include "../navigation/execution/stop.h"
#include "../navigation/profile/profile.h"
#include "rgn_internal_jni_mission_NativeRobotPeer.h"

namespace rgn_java::jni::mission {
using Status = rgn::DecisionStatus;
jobject openRobot(JNIEnv& env, Status status, std::unique_ptr<RobotOwner> owner, RobotApi api) {
    const bool standard = api == RobotApi::journey;
    auto& call = *Call::current();
    const auto cause = call.cause();
    const auto make = [&](jobject value) {
        return construct(env,
                         standard ? "rgn/mission/RobotJourney$Open" : "rgn/mission/Robot$Open",
                         "(Lrgn/mission/MissionStatus;Ljava/util/Optional;Ljava/util/Optional;)V",
                         mission::status(env, status),
                         optional(env, value),
                         optional(env, cause));
    };
    const auto result =
        owner ? publishPeer(env,
                            std::move(owner),
                            [&](jlong handle) {
                                return make(construct(env,
                                                      standard
                                                          ? "rgn/internal/jni/mission/NativeJourney"
                                                          : "rgn/internal/jni/mission/NativeRobot",
                                                      "(J)V",
                                                      handle));
                            })
              : make(nullptr);
    call.resultOwnsCause(cause);
    return result;
}

rgn::RobotLimits readLimits(JNIEnv& env, Record& input) {
    const auto duration = readOptionalLong(
        env, input.object("maximumPlanningNanosPerPoll", "Ljava/util/OptionalLong;"));
    return {
        readInstanceLimits(env, input.object("mission", "Lrgn/mission/MissionInstance$Limits;")),
        size(input.wide("maximumBytes")),
        size(input.wide("maximumNavigationActions")),
        size(input.wide("maximumHostScratchBytes")),
        static_cast<std::uint64_t>(input.wide("planningCredits")),
        static_cast<std::uint64_t>(input.wide("executionCredits")),
        static_cast<std::uint64_t>(input.wide("planningStepsPerPoll")),
        duration ? std::optional{std::chrono::nanoseconds{*duration}} : std::nullopt};
}

std::shared_ptr<RobotHost> configureRobot(JNIEnv& env,
                                          rgn::RobotBuilder& builder,
                                          jobject profileValue,
                                          jobject contextValue,
                                          jobject regional,
                                          jobject host,
                                          Record& limits) {
    std::optional<rgn::NavigationConfiguration> configuration;
    if (profileValue) {
        const auto& captured =
            readPeer<profile::ProfilePeer>(
                env, profileValue, "rgn/internal/jni/navigation/profile/NativeProfile")
                .value;
        configuration = captured.configuration;
        builder.usingProfile(captured);
    }
    if (contextValue)
        builder.in(readPeer<navigation::ContextPeer>(
                       env, contextValue, "rgn/internal/jni/navigation/context/NativeContext")
                       .value);
    if (regional) {
        Record selection(env, regional);
        builder.regional(navigation::captureStaticRegistry(
            env,
            selection.object("searches", "Lrgn/internal/jni/navigation/search/NativeRegistries;")));
    }
    auto bridge = std::make_shared<RobotHost>(
        env, host, std::move(configuration), size(limits.wide("maximumTransportBytes")));
    builder.host(bridge);
    return bridge;
}
}
using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_mission_NativeRobotPeer_navigationValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        return peer<RobotOwner>(handle).visit([&](const auto& robot) {
            const auto current = robot.navigation();
            return optional(*env, current ? robotNavigation(*env, robot, *current) : nullptr);
        });
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobotPeer_stoppedValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumBytes) {
    return invoke<jobject>(*env, [&] {
        auto proof =
            peer<RobotOwner>(handle).visit([](const auto& robot) { return robot.stopped(); });
        return navigation::execution::captureStop(
            *env,
            proof ? std::optional<navigation::execution::StopProof>{*proof} : std::nullopt,
            size(maximumBytes));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobotPeer_pendingValue(JNIEnv* env,
                                                                                     jclass,
                                                                                     jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto* pending = peer<RobotOwner>(handle).visit(
            [](const auto& robot) { return robot.pendingMovement(); });
        navigation::reserveLocals(*env);
        return optional(*env, pending ? navigation::execution::command(*env, *pending) : nullptr);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobotPeer_samplesValue(
    JNIEnv* env, jclass, jlong handle, jlong sequence, jobject source, jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        owner.host().begin();
        const auto world = owner.host().liveWorld();
        return navigation::execution::samples(
            *env,
            world ? &world->value() : nullptr,
            owner.visit([](const auto& robot) { return robot.pendingMovement(); }),
            sequence,
            source,
            limits);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobotPeer_receiveValue(
    JNIEnv* env, jclass, jlong handle, jobject value, jlong credits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        owner.host().begin();
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return owner.visit([&](auto& robot) {
            const auto receipt = navigation::execution::readReceipt(*env, value);
            auto result = robot.receiveMovement(receipt, work);
            if constexpr (std::is_same_v<std::remove_cvref_t<decltype(robot)>, rgn::RobotJourney>) {
                auto& state = owner.standard();
                state.started = true;
                if (state.recording)
                    state.recording->writer.receipt({receipt, work.limit()}, result);
            }
            return robotMovement(*env, robot, result.status, std::move(result.update));
        });
    });
}
