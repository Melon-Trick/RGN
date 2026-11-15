// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "owner.h"
#include "../../movement/values.h"
#include "../profile/profile.h"
#include <limits>
#include "rgn_internal_jni_navigation_steering_NativeSteeringExecution.h"

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace local = rgn_java::jni::navigation::steering_execution;
namespace execution = rgn_java::jni::navigation::execution;
namespace movement = rgn_java::jni::movement;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_profileLimitsValue(
    JNIEnv* env, jclass, jobject profile, jlong work, jlong conversion) {
    return invoke<jobject>(*env, [&] {
        const auto& values = readPeer<rgn_java::jni::profile::ProfilePeer>(
                                 *env, profile, "rgn/internal/jni/navigation/profile/NativeProfile")
                                 .value.configuration.values();
        auto bytes = navigation::size(conversion);
        const auto maximum = static_cast<std::size_t>(std::numeric_limits<jlong>::max());
        // Four independently configured simultaneous caps: O(1) checked sum,
        // no table/model copy or grant creation. Shared model payload, fixed
        // controls, VM and standard allocator metadata are separate.
        for (const auto amount : {values.checks.maximumBytes,
                                  values.execution.maximumSamplingBytes,
                                  values.steering ? values.steering->maximumScratchBytes : 0}) {
            if (amount > maximum - bytes)
                return optional(*env, nullptr);
            bytes += amount;
        }
        navigation::size(work);
        return optional(
            *env,
            construct(*env,
                      "rgn/internal/jni/navigation/steering/NativeSteeringExecution$Limits",
                      "(JJJ)V",
                      work,
                      static_cast<jlong>(bytes),
                      static_cast<jlong>(local::Peer::handleBytes())));
    });
}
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
