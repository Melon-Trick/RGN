// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "condition_source.h"
#include "values.h"
#include "rgn_internal_jni_mission_NativeCondition.h"
#include "rgn_internal_jni_mission_NativeConditionBuilder.h"

namespace {
using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;
using ConditionSetup = Setup<rgn::ConditionBuilder, rgn::ConditionLimits>;
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeConditionBuilder_createValue(
    JNIEnv* env, jclass, jlong nodes, jlong depth, jlong bytes, jlong work) {
    return invoke<jobject>(*env, [&] {
        auto setup = std::make_unique<ConditionSetup>(
            rgn::ConditionLimits{size(nodes), size(depth), size(bytes)}, work);
        return publishPeer(*env, std::move(setup), [&](jlong handle) {
            return construct(
                *env, "rgn/internal/jni/mission/NativeConditionBuilder", "(J)V", handle);
        });
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeConditionBuilder_appendValue(
    JNIEnv* env, jclass, jlong handle, jint operation, jlong predicate) {
    invoke<jboolean>(*env, [&] {
        auto& builder = peer<ConditionSetup>(handle).builder();
        switch (operation) {
            case rgn_internal_jni_mission_NativeConditionBuilder_TEST:
                builder.test({std::bit_cast<std::uint64_t>(predicate)});
                break;
            case rgn_internal_jni_mission_NativeConditionBuilder_ALL:
                builder.all();
                break;
            case rgn_internal_jni_mission_NativeConditionBuilder_ANY:
                builder.any();
                break;
            case rgn_internal_jni_mission_NativeConditionBuilder_NOT:
                builder.negate();
                break;
            case rgn_internal_jni_mission_NativeConditionBuilder_XOR:
                builder.exclusiveOr();
                break;
            case rgn_internal_jni_mission_NativeConditionBuilder_EXACTLY_ONE:
                builder.exactlyOne();
                break;
            case rgn_internal_jni_mission_NativeConditionBuilder_END:
                builder.end();
                break;
            default:
                throw std::invalid_argument("Unknown condition builder operation");
        }
        return JNI_TRUE;
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_mission_NativeConditionBuilder_buildValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto built = peer<ConditionSetup>(handle).builder().build();
        return buildResult(*env,
                           "rgn/mission/MissionCondition$Build",
                           "rgn/internal/jni/mission/NativeCondition",
                           built.status,
                           std::move(built.condition));
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeConditionBuilder_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &peer<ConditionSetup>(handle);
        return JNI_TRUE;
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeCondition_evaluateValue(
    JNIEnv* env, jclass, jlong handle, jobject source, jlong credits, jlong scratch) {
    return invoke<jobject>(*env, [&] {
        ConditionSource callback(*env, source);
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        const auto evaluated =
            peer<rgn::Condition>(handle).evaluate(callback, context, {size(scratch)});
        auto& call = *Call::current();
        const auto cause = call.cause();
        const auto result = construct(
            *env,
            "rgn/mission/MissionCondition$Evaluation",
            "(Lrgn/mission/MissionCondition$Reading;Lrgn/mission/MissionStatistics;Ljava/util/Optional;)V",
            reading(*env, evaluated.result),
            statistics(*env, evaluated.statistics),
            optional(*env, cause));
        call.resultOwnsCause(cause);
        return result;
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeCondition_destroyValue(JNIEnv* env,
                                                                                  jclass,
                                                                                  jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &peer<rgn::Condition>(handle);
        return JNI_TRUE;
    });
}
