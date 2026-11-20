// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "condition_source.h"
#include "values.h"
#include "rgn_internal_jni_mission_NativeDecision.h"
#include "rgn_internal_jni_mission_NativeDecisionBuilder.h"
#include <rgn/mission/decision.h>

namespace {
using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;
using DecisionSetup = Setup<rgn::DecisionBuilder, rgn::DecisionLimits>;
constexpr char conditionType[] = "rgn/internal/jni/mission/NativeCondition";
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeDecisionBuilder_createValue(
    JNIEnv* env, jclass, jlong branches, jlong bytes, jlong work) {
    return invoke<jobject>(*env, [&] {
        auto setup =
            std::make_unique<DecisionSetup>(rgn::DecisionLimits{size(branches), size(bytes)}, work);
        return publishPeer(*env, std::move(setup), [&](jlong handle) {
            return construct(
                *env, "rgn/internal/jni/mission/NativeDecisionBuilder", "(J)V", handle);
        });
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeDecisionBuilder_appendValue(
    JNIEnv* env, jclass, jlong handle, jint operation, jobject condition, jlong destination) {
    invoke<jboolean>(*env, [&] {
        auto& builder = peer<DecisionSetup>(handle).builder();
        const rgn::DecisionBranch branch{std::bit_cast<std::uint64_t>(destination)};
        switch (operation) {
            case rgn_internal_jni_mission_NativeDecisionBuilder_IF_THEN:
                builder.ifThen(readPeer<rgn::Condition>(*env, condition, conditionType), branch);
                break;
            case rgn_internal_jni_mission_NativeDecisionBuilder_ELSE_IF:
                builder.elseIf(readPeer<rgn::Condition>(*env, condition, conditionType), branch);
                break;
            case rgn_internal_jni_mission_NativeDecisionBuilder_OTHERWISE:
                builder.otherwise(branch);
                break;
            case rgn_internal_jni_mission_NativeDecisionBuilder_ON_UNKNOWN:
                builder.onUnknown(branch);
                break;
            default:
                throw std::invalid_argument("Unknown decision builder operation");
        }
        return JNI_TRUE;
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_mission_NativeDecisionBuilder_buildValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto built = peer<DecisionSetup>(handle).builder().build();
        return buildResult(*env,
                           "rgn/mission/MissionDecision$Build",
                           "rgn/internal/jni/mission/NativeDecision",
                           built.status,
                           std::move(built.decision));
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeDecisionBuilder_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &peer<DecisionSetup>(handle);
        return JNI_TRUE;
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeDecision_selectValue(
    JNIEnv* env, jclass, jlong handle, jobject source, jlong credits, jlong scratch) {
    return invoke<jobject>(*env, [&] {
        ConditionSource callback(*env, source);
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        const auto selected =
            peer<rgn::Decision>(handle).select(callback, context, {size(scratch)});
        const auto branch = selected.branch
                                ? construct(*env,
                                            "rgn/mission/MissionDecision$Branch",
                                            "(J)V",
                                            std::bit_cast<jlong>(selected.branch->value))
                                : nullptr;
        auto& call = *Call::current();
        const auto cause = call.cause();
        const auto result = construct(
            *env,
            "rgn/mission/MissionDecision$Selection",
            "(Lrgn/mission/MissionStatus;Ljava/util/Optional;JLrgn/mission/MissionStatistics;Ljava/util/Optional;)V",
            status(*env, selected.status),
            optional(*env, branch),
            selected.guard ? static_cast<jlong>(*selected.guard) : jlong{-1},
            statistics(*env, selected.statistics),
            optional(*env, cause));
        call.resultOwnsCause(cause);
        return result;
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeDecision_destroyValue(JNIEnv* env,
                                                                                 jclass,
                                                                                 jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &peer<rgn::Decision>(handle);
        return JNI_TRUE;
    });
}
