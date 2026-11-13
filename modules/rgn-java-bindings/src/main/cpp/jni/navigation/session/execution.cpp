// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session.h"
#include "../execution/values.h"
#include "../execution/stop.h"
#include "../../movement/values.h"
#include "../../movement/engagement.h"
#include "rgn_internal_jni_navigation_session_NativeSession.h"

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace execution = rgn_java::jni::navigation::execution;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_admitValue(
    JNIEnv* env, jclass, jlong handle, jobject revision, jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        Record bounded(*env, limits);
        if (navigation::size(bounded.wide("maximumControlBytes")) < sizeof(rgn::WorkBudget))
            return execution::admission(
                *env,
                owner.executionView(),
                {rgn::NavigationAdmissionStatus::refused, {rgn::NavigationIssue::memoryLimit}},
                0,
                sizeof(rgn::WorkBudget));
        const auto identity = movement::readRevision(*env, revision);
        if (!identity.identity || !identity.revision)
            return execution::admission(
                *env,
                owner.executionView(),
                {rgn::NavigationAdmissionStatus::refused, {rgn::NavigationIssue::invalidInput}},
                0,
                sizeof(rgn::WorkBudget));
        auto work = std::make_unique<rgn::WorkBudget>(navigation::size(bounded.wide("work")));
        const auto result = owner.value->admit(identity, *work);
        const auto used = work->used();
        // Grant adoption is based on native commit, never the eventual report or
        // Java publication. The same execution owner can outlive planning repair.
        if (result.committed)
            owner.executionWork = std::move(work);
        owner.settled();
        return execution::admission(
            *env, owner.executionView(), result, used, sizeof(rgn::WorkBudget));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_executionValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = navigation::sessionPeer(handle);
        const auto observed = owner.executionView();
        return execution::result(*env, observed, execution::current(observed));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_proposeValue(
    JNIEnv* env, jclass, jlong handle, jobject observation, jdouble step) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        const auto result =
            owner.value->propose(movement::readObservation(*env, observation), step);
        owner.settled();
        return execution::result(*env,
                                 owner.executionView(),
                                 result ? std::optional{result->update} : std::nullopt,
                                 result && result->command ? &*result->command : nullptr);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_acknowledgeValue(
    JNIEnv* env, jclass, jlong handle, jobject receipt) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        const auto result = owner.value->acknowledge(execution::readReceipt(*env, receipt));
        owner.settled();
        return execution::result(*env, owner.executionView(), result);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_interruptValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        const auto update = owner.value->requestInterruption();
        return execution::result(*env, owner.executionView(), update);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_pendingValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = navigation::sessionPeer(handle);
        const auto observed = owner.executionView();
        return execution::result(*env, observed, execution::current(observed), observed.pending);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_samplePendingValue(
    JNIEnv* env, jclass, jlong handle, jlong sequence, jobject revision, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        return execution::samples(
            *env, owner.live->value(), owner.value->pending(), sequence, revision, limits);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_engagementValue(
    JNIEnv* env, jclass, jlong handle, jlong bytes) {
    return invoke<jobject>(*env, [&] {
        return movement::captureEngagement(
            *env, navigation::sessionPeer(handle).value->engagement(), navigation::size(bytes));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_stoppedValue(
    JNIEnv* env, jclass, jlong handle, jlong bytes) {
    return invoke<jobject>(*env, [&] {
        return execution::captureStop(
            *env, navigation::sessionPeer(handle).value->stopped(), navigation::size(bytes));
    });
}
