// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "owner.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_steering_NativeSteeringExecution.h"

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace local = rgn_java::jni::navigation::steering_execution;
namespace execution = rgn_java::jni::navigation::execution;
namespace movement = rgn_java::jni::movement;
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_controlBytesValue(JNIEnv* env,
                                                                                    jclass) {
    return invokeValue<jlong>(*env, [&] { return static_cast<jlong>(local::Peer::handleBytes()); });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_frontierValue(JNIEnv* env,
                                                                                jclass,
                                                                                jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto value = local::peer(handle).value->steeringFrontier();
        return optional(*env, value ? movement::observation(*env, *value) : nullptr);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_resourcesValue(JNIEnv* env,
                                                                                 jclass,
                                                                                 jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = local::peer(handle);
        const auto refusal = owner.resource();
        return construct(
            *env,
            "rgn/internal/jni/navigation/steering/NativeSteeringExecution$Resources",
            "(JJJLjava/util/Optional;J)V",
            static_cast<jlong>(owner.work.used()),
            static_cast<jlong>(owner.memory.resident()),
            static_cast<jlong>(owner.memory.peak()),
            optional(*env, refusal ? movement::movementStatus(*env, *refusal) : nullptr),
            static_cast<jlong>(owner.work.exhausted() ? 0
                                                      : owner.work.limit() - owner.work.used()));
    });
}
JNIEXPORT void JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_destroyValue(JNIEnv* env,
                                                                               jclass,
                                                                               jlong handle) {
    invoke<bool>(*env, [&] {
        auto& owner = local::peer(handle);
        execution::requireReleased(execution::view(owner.value));
        delete &owner;
        return true;
    });
}
