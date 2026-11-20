// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "access.h"
#include "stop.h"
#include "../regional/repair.h"
#include "../../movement/values.h"
#include "../../movement/engagement.h"
#include "rgn_internal_jni_navigation_execution_NativeExecution.h"

using namespace rgn_java::jni;
namespace execution = rgn_java::jni::navigation::execution;
namespace owner_access = execution::detail;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_execution_NativeExecution_samplingBytesValue(JNIEnv* env,
                                                                              jclass,
                                                                              jobject source) {
    return invoke<jlong>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) -> jlong {
            using Owner = std::remove_reference_t<decltype(owner)>;
            if constexpr (std::is_same_v<Owner, navigation::steering_execution::Peer>)
                return std::visit(
                    [](const auto& configuration) -> jlong {
                        using Configuration = std::decay_t<decltype(configuration)>;
                        if constexpr (std::is_same_v<Configuration, rgn::NavigationConfiguration>)
                            return configuration.values().execution.maximumSamplingBytes;
                        else
                            return configuration.execution.maximumSamplingBytes;
                    },
                    owner.configuration);
            else {
                if constexpr (std::is_same_v<Owner, navigation::PlanPeer>) {
                    if (owner.direct)
                        return owner.direct->settings.maximumSamplingBytes;
                    if (owner.regionalAttempt)
                        return owner.regionalAttempt->owner->configuration.values()
                            .execution.maximumSamplingBytes;
                }
                return owner.value->configuration().values().execution.maximumSamplingBytes;
            }
        });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_execution_NativeExecution_executionValue(
    JNIEnv* env, jclass, jobject source) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) {
            const auto view = owner_access::currentView(owner);
            return execution::result(*env, view, execution::current(view));
        });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_execution_NativeExecution_pendingValue(
    JNIEnv* env, jclass, jobject source) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) {
            const auto view = owner_access::currentView(owner);
            return execution::result(*env, view, execution::current(view), view.pending);
        });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_execution_NativeExecution_proposeValue(
    JNIEnv* env, jclass, jobject source, jobject observation, jdouble step) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) {
            owner.begin();
            if constexpr (!std::is_same_v<std::remove_reference_t<decltype(owner)>,
                                          navigation::SessionPeer>) {
                if (!owner_access::slot(owner))
                    return execution::result(*env, owner_access::currentView(owner), {});
            }
            const auto proposal =
                owner_access::propose(owner, movement::readObservation(*env, observation), step);
            return execution::result(*env,
                                     owner_access::currentView(owner),
                                     proposal ? std::optional{proposal->update} : std::nullopt,
                                     proposal && proposal->command ? &*proposal->command : nullptr);
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeExecution_acknowledgeValue(JNIEnv* env,
                                                                            jclass,
                                                                            jobject source,
                                                                            jobject receipt) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) {
            owner.begin();
            if constexpr (!std::is_same_v<std::remove_reference_t<decltype(owner)>,
                                          navigation::SessionPeer>) {
                if (!owner_access::slot(owner))
                    return execution::result(*env, owner_access::currentView(owner), {});
            }
            const auto update =
                owner_access::acknowledge(owner, execution::readReceipt(*env, receipt));
            return execution::result(*env, owner_access::currentView(owner), update);
        });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_execution_NativeExecution_interruptValue(
    JNIEnv* env, jclass, jobject source) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) {
            const auto update = owner_access::interrupt(owner);
            return execution::result(*env, owner_access::currentView(owner), update);
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeExecution_samplePendingValue(
    JNIEnv* env, jclass, jobject source, jlong sequence, jobject revision, jobject limits) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) {
            owner.begin();
            return execution::samples(*env,
                                      &owner_access::world(owner),
                                      owner_access::currentView(owner).pending,
                                      sequence,
                                      revision,
                                      limits);
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeExecution_engagementValue(JNIEnv* env,
                                                                           jclass,
                                                                           jobject source,
                                                                           jlong bytes) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) {
            return movement::captureEngagement(
                *env, owner_access::engagement(owner), navigation::size(bytes));
        });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_execution_NativeExecution_stoppedValue(
    JNIEnv* env, jclass, jobject source, jlong bytes, jboolean partial) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) {
            if (partial) {
                const auto* authority = owner_access::currentAuthority(owner);
                return execution::captureStop(
                    *env,
                    authority ? rgn::NavigationPartialContinuation::capture(*authority)
                              : std::nullopt,
                    navigation::size(bytes));
            }
            return execution::captureStop(
                *env, owner_access::stopped(owner), navigation::size(bytes));
        });
    });
}
