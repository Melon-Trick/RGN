// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "robot_peer.h"
#include "robot_values.h"
#include "action_values.h"
#include "declarations.h"
#include "observation.h"
#include "payload.h"
#include "../movement/values.h"
#include "rgn_internal_jni_mission_NativeRobot.h"

using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;
using Status = rgn::DecisionStatus;

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_open(JNIEnv* env,
                                                                         jclass,
                                                                         jlong owner,
                                                                         jlong body,
                                                                         jobject machine,
                                                                         jobject profileValue,
                                                                         jobject contextValue,
                                                                         jobject regional,
                                                                         jobject host,
                                                                         jlong resource,
                                                                         jobjectArray actions,
                                                                         jobject options,
                                                                         jlong credits,
                                                                         jlong time) {
    return invoke<jobject>(*env, [&] {
        if (!machine || !host)
            return openRobot(*env, Status::invalidInput);
        Record limits(*env, options);
        const auto configured = readLimits(*env, limits);
        DeclarationInput input(static_cast<std::uint64_t>(credits),
                               size(limits.wide("maximumInputBytes")));
        const auto declared = input.read<rgn::MissionActionId>(
            *env, actions, configured.maximumNavigationActions, [](JNIEnv& env, jobject action) {
                return rgn::MissionActionId{readId(env, action)};
            });
        if (!declared)
            return openRobot(*env, input.status());
        const auto& stateMachine = readPeer<rgn::StateMachine>(
            *env, machine, "rgn/internal/jni/mission/NativeStateMachine");
        rgn::RobotBuilder builder(std::bit_cast<std::uint64_t>(owner),
                                  {std::bit_cast<std::uint64_t>(body)});
        auto bridge =
            configureRobot(*env, builder, profileValue, contextValue, regional, host, limits);
        auto result = builder.mission(stateMachine)
                          .navigationActions(*declared, {std::bit_cast<std::uint64_t>(resource)})
                          .open(configured, input.context(), rgn::MissionTime{time});
        if (!result.robot)
            return openRobot(*env, result.status);
        return openRobot(
            *env,
            result.status,
            std::make_unique<CustomRobot>(std::move(bridge), std::move(*result.robot)));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_stateValue(JNIEnv* env,
                                                                               jclass,
                                                                               jlong handle) {
    return invoke<jobject>(
        *env, [&] { return stateId(*env, peer<RobotOwner>(handle).custom().controller.state()); });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_postValue(
    JNIEnv* env, jclass, jlong handle, jobject event, jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return postStatus(
            *env, peer<RobotOwner>(handle).custom().controller.post(readEvent(*env, event), work));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_factValue(
    JNIEnv* env, jclass, jlong handle, jlong id, jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return factReading(*env,
                           peer<RobotOwner>(handle).custom().controller.fact(
                               {std::bit_cast<std::uint64_t>(id)}, work));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_setFactValue(
    JNIEnv* env, jclass, jlong handle, jobject write, jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return status(
            *env,
            peer<RobotOwner>(handle).custom().controller.setFact(readWrite(*env, write), work));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_advanceValue(
    JNIEnv* env, jclass, jlong handle, jlong time, jlong credits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle).custom();
        if (owner.actions.awaitingOrder())
            throw std::logic_error("Robot action order must be retrieved before advancing");
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        return stepValue(*env, owner.controller.advance(rgn::MissionTime{time}, context));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_nextActionValue(JNIEnv* env,
                                                                                    jclass,
                                                                                    jlong handle,
                                                                                    jlong credits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle).custom();
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        return owner.actions.next(
            [&] {
                owner.host().begin();
                auto value = owner.controller.nextAction(context);
                owner.host().releaseFollowingInput();
                return value;
            },
            [&](const auto& value) { return robotActionPoll(*env, value); });
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_changeValue(
    JNIEnv* env, jclass, jlong handle, jint operation, jobject value, jlong credits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle).custom();
        if (owner.actions.awaitingOrder())
            return status(*env, Status::refused);
        auto& robot = owner.controller;
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        switch (operation) {
            case rgn_internal_jni_mission_NativeRobot_RECEIVE:
                return status(*env, robot.receiveAction(readActionReceipt(*env, value), work));
            case rgn_internal_jni_mission_NativeRobot_CANCEL:
                return status(*env, robot.cancelAction(work));
            case rgn_internal_jni_mission_NativeRobot_RESUME:
                return status(*env, robot.resumeAction(work));
        }
        throw std::invalid_argument("Unknown Robot action operation");
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_mission_NativeRobot_proposeValue(JNIEnv* env,
                                                       jclass,
                                                       jlong handle,
                                                       jobject observation,
                                                       jdouble step,
                                                       jlong credits,
                                                       jobject neighbors,
                                                       jlong maximumBytes) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle).custom();
        auto& robot = owner.controller;
        owner.host().begin();
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::RobotMovementProposal result{Status::ready, {}};
        result.status = withAvoidance(env, neighbors, maximumBytes, work, [&](const auto* input) {
            result = robot.proposeMovement(
                movement::readObservation(*env, observation), step, work, input);
            return result.status;
        });
        return robotMovement(
            *env,
            robot,
            result.status,
            result.proposal ? std::optional{result.proposal->update} : std::nullopt,
            result.proposal && result.proposal->command ? &*result.proposal->command : nullptr);
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeRobot_destroyValue(JNIEnv* env,
                                                                              jclass,
                                                                              jlong handle) {
    invoke<jboolean>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle).custom();
        const auto& robot = owner.controller;
        const auto current = robot.navigation();
        navigation::execution::requireReleased({current ? current->execution : std::nullopt,
                                                robot.arrival(),
                                                robot.pendingMovement()});
        if (robot.hasOutstandingAction())
            throw std::logic_error("Robot action receipts are still outstanding");
        delete &owner;
        return JNI_TRUE;
    });
}
