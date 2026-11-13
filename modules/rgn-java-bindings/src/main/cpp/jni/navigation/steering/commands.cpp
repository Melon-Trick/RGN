// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "owner.h"
#include "../execution/stop.h"
#include "../../movement/values.h"
#include "../../movement/engagement.h"
#include "rgn_internal_jni_navigation_steering_NativeSteeringExecution.h"

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace local = rgn_java::jni::navigation::steering_execution;
namespace execution = rgn_java::jni::navigation::execution;
namespace movement = rgn_java::jni::movement;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_executionValue(JNIEnv* env,
                                                                                 jclass,
                                                                                 jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto view = execution::view(local::peer(handle).value);
        return execution::result(*env, view, execution::current(view));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_proposeValue(
    JNIEnv* env, jclass, jlong handle, jobject observed, jdouble step) {
    return invoke<jobject>(*env, [&] {
        auto& owner = local::peer(handle);
        owner.begin();
        const auto result = owner.value->propose(movement::readObservation(*env, observed), step);
        return execution::result(*env,
                                 execution::view(owner.value),
                                 result.update,
                                 result.command ? &*result.command : nullptr);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_acknowledgeValue(
    JNIEnv* env, jclass, jlong handle, jobject receipt) {
    return invoke<jobject>(*env, [&] {
        auto& owner = local::peer(handle);
        owner.begin();
        const auto result = owner.value->acknowledge(execution::readReceipt(*env, receipt));
        return execution::result(*env, execution::view(owner.value), result);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_interruptValue(JNIEnv* env,
                                                                                 jclass,
                                                                                 jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& owner = local::peer(handle);
        const auto result = owner.value->requestInterruption();
        return execution::result(*env, execution::view(owner.value), result);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_pendingValue(JNIEnv* env,
                                                                               jclass,
                                                                               jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto view = execution::view(local::peer(handle).value);
        return execution::result(*env, view, execution::current(view), view.pending);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_samplePendingValue(
    JNIEnv* env, jclass, jlong handle, jlong sequence, jobject revision, jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = local::peer(handle);
        owner.begin();
        return execution::samples(*env,
                                  owner.world->value(),
                                  execution::view(owner.value).pending,
                                  sequence,
                                  revision,
                                  limits);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_engagementValue(JNIEnv* env,
                                                                                  jclass,
                                                                                  jlong handle,
                                                                                  jlong bytes) {
    return invoke<jobject>(*env, [&] {
        return movement::captureEngagement(
            *env, local::peer(handle).value->engagement(), navigation::size(bytes));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_stoppedValue(JNIEnv* env,
                                                                               jclass,
                                                                               jlong handle,
                                                                               jlong bytes) {
    return invoke<jobject>(*env, [&] {
        return execution::captureStop(*env,
                                      rgn::NavigationStop::capture(*local::peer(handle).value),
                                      navigation::size(bytes));
    });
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
            "(JJJLjava/util/Optional;)V",
            static_cast<jlong>(owner.work.used()),
            static_cast<jlong>(owner.memory.resident()),
            static_cast<jlong>(owner.memory.peak()),
            optional(*env, refusal ? movement::movementStatus(*env, *refusal) : nullptr));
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
