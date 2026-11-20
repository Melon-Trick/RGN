// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "observation.h"
#include "payload.h"
#include "values.h"
#include "rgn_internal_jni_mission_NativeMissionInstance.h"

namespace {
using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;

jobject postStatus(JNIEnv& env, rgn::MissionPostStatus status) {
    using Post = rgn::MissionPostStatus;
    const auto label = [status] {
        switch (status) {
            case Post::accepted:
                return "ACCEPTED";
            case Post::invalidInput:
                return "INVALID_INPUT";
            case Post::queueFull:
                return "QUEUE_FULL";
            case Post::terminal:
                return "TERMINAL";
            case Post::busy:
                return "BUSY";
            case Post::workLimit:
                return "WORK_LIMIT";
        }
        throw std::invalid_argument("Unknown mission post status");
    }();
    return enumValue(env,
                     "rgn/mission/MissionInstance$PostStatus",
                     label,
                     "Lrgn/mission/MissionInstance$PostStatus;");
}

jobject outcome(JNIEnv& env, rgn::MissionOutcome state) {
    using Outcome = rgn::MissionOutcome;
    const auto label = [state] {
        switch (state) {
            case Outcome::blocked:
                return "BLOCKED";
            case Outcome::idle:
                return "IDLE";
            case Outcome::terminal:
                return "TERMINAL";
            case Outcome::ignored:
                return "IGNORED";
            case Outcome::transitioned:
                return "TRANSITIONED";
        }
        throw std::invalid_argument("Unknown mission outcome");
    }();
    return enumValue(
        env, "rgn/mission/MissionInstance$Outcome", label, "Lrgn/mission/MissionInstance$Outcome;");
}

jobject stepValue(JNIEnv& env, const rgn::MissionStep& step) {
    const auto eventId = step.event ? construct(env,
                                                "rgn/mission/MissionEvent$Id",
                                                "(J)V",
                                                std::bit_cast<jlong>(step.event->value))
                                    : nullptr;
    auto& call = *Call::current();
    const auto cause = call.cause();
    const auto result = construct(
        env,
        "rgn/mission/MissionInstance$Step",
        "(Lrgn/mission/MissionInstance$Outcome;Lrgn/mission/MissionStatus;Lrgn/mission/StateMachine$StateId;Ljava/util/Optional;JLrgn/mission/MissionStatistics;JJLjava/util/Optional;)V",
        outcome(env, step.outcome),
        status(env, step.status),
        stateId(env, step.state),
        optional(env, eventId),
        indexOrAbsent(step.transition),
        statistics(env, step.statistics),
        indexOrAbsent(step.timer),
        static_cast<jlong>(step.submachineDepth),
        optional(env, cause));
    call.resultOwnsCause(cause);
    return result;
}
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeMissionInstance_snapshotValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& instance = peer<rgn::MissionInstance>(handle);
        const auto report = instance.statistics();
        return construct(*env,
                         "rgn/mission/MissionInstance$Snapshot",
                         "(Lrgn/mission/StateMachine$StateId;ZJJJJJJ)V",
                         stateId(*env, instance.state()),
                         static_cast<jboolean>(instance.terminal()),
                         std::bit_cast<jlong>(instance.revision()),
                         static_cast<jlong>(report.queuedEvents),
                         static_cast<jlong>(report.residentBytes),
                         static_cast<jlong>(report.peakBytes),
                         static_cast<jlong>(report.activeTimers),
                         report.nextDeadline ? static_cast<jlong>(report.nextDeadline->count())
                                             : jlong{-1});
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeMissionInstance_postValue(
    JNIEnv* env, jclass, jlong handle, jobject event, jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return postStatus(*env,
                          peer<rgn::MissionInstance>(handle).post(readEvent(*env, event), work));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeMissionInstance_factValue(
    JNIEnv* env, jclass, jlong handle, jlong id, jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return factReading(
            *env,
            peer<rgn::MissionInstance>(handle).fact({std::bit_cast<std::uint64_t>(id)}, work));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeMissionInstance_setFactValue(
    JNIEnv* env, jclass, jlong handle, jobject write, jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return status(*env,
                      peer<rgn::MissionInstance>(handle).setFact(readWrite(*env, write), work));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeMissionInstance_advanceValue(
    JNIEnv* env, jclass, jlong handle, jlong time, jobject observation, jlong credits) {
    return invoke<jobject>(*env, [&] {
        Observation callback(*env, observation);
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        return stepValue(
            *env,
            peer<rgn::MissionInstance>(handle).advance(rgn::MissionTime{time}, callback, context));
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeMissionInstance_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &peer<rgn::MissionInstance>(handle);
        return JNI_TRUE;
    });
}
