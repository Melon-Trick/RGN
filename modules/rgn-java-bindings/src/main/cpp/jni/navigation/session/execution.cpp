// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session.h"
#include "../execution/values.h"
#include "../execution/stop.h"
#include "../../movement/values.h"
#include "../../movement/engagement.h"
#include "rgn_internal_jni_navigation_session_NativeSession.h"
#include <bit>

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace execution = rgn_java::jni::navigation::execution;
namespace {
std::optional<rgn::ExecutionUpdate> current(const navigation::SessionPeer& owner) {
    const auto report = owner.value->execution();
    return report ? std::optional{rgn::ExecutionUpdate{rgn::ExecutionEvent::none, *report}}
                  : std::nullopt;
}
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_admitValue(
    JNIEnv* env, jclass, jlong handle, jobject revision, jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        Record bounded(*env, limits);
        if (navigation::size(bounded.wide("maximumControlBytes")) < sizeof(rgn::WorkBudget))
            return execution::admission(
                *env,
                owner,
                {rgn::NavigationAdmissionStatus::refused, {rgn::NavigationIssue::memoryLimit}},
                0);
        const auto identity = movement::readRevision(*env, revision);
        if (!identity.identity || !identity.revision)
            return execution::admission(
                *env,
                owner,
                {rgn::NavigationAdmissionStatus::refused, {rgn::NavigationIssue::invalidInput}},
                0);
        auto work = std::make_unique<rgn::WorkBudget>(navigation::size(bounded.wide("work")));
        const auto result = owner.value->admit(identity, *work);
        const auto used = work->used();
        // Grant adoption is based on native commit, never the eventual report or
        // Java publication. The same execution owner can outlive planning repair.
        if (result.committed)
            owner.executionWork = std::move(work);
        owner.settled();
        return execution::admission(*env, owner, result, used);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_executionValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = navigation::sessionPeer(handle);
        return execution::result(*env, owner, current(owner));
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
                                 owner,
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
        return execution::result(*env, owner, result);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_interruptValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        return execution::result(*env, owner, owner.value->requestInterruption());
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_pendingValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = navigation::sessionPeer(handle);
        return execution::result(*env, owner, current(owner), owner.value->pending());
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_samplePendingValue(
    JNIEnv* env, jclass, jlong handle, jlong sequence, jobject revision, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        Record bounded(*env, limits);
        rgn::WorkBudget work(navigation::size(bounded.wide("work")));
        const auto cap = navigation::size(bounded.wide("scratchBytes"));
        rgn::QuotaResource memory(cap, *std::pmr::new_delete_resource());
        const auto* pending = owner.value->pending();
        auto detail = rgn::MovementStatus::ready;
        bool sampled = false;
        const char* code = "ABSENT";
        rgn::MovementSample begin{}, end{};
        if (pending && pending->sequence() == std::bit_cast<std::uint64_t>(sequence)
            && pending->kind() == rgn::MovementCommandKind::advance) {
            const auto source = movement::readRevision(*env, revision);
            if (source != pending->candidate().sourceRevision() || source != owner.live->revision())
                detail = rgn::MovementStatus::stale;
            else {
                // Constant two native samples. Scratch peaks per sample, under
                // the caller's aggregate cap; native model work is cumulative.
                // No movement grant, command, model root or Java curve is added.
                const auto first = rgn::sampleMovement(*pending->model(),
                                                       pending->candidate(),
                                                       pending->begin(),
                                                       owner.live->value(),
                                                       cap,
                                                       work,
                                                       memory);
                detail = first.status;
                if (detail == rgn::MovementStatus::ready) {
                    const auto last = rgn::sampleMovement(*pending->model(),
                                                          pending->candidate(),
                                                          pending->end(),
                                                          owner.live->value(),
                                                          cap,
                                                          work,
                                                          memory);
                    detail = last.status;
                    if (detail == rgn::MovementStatus::ready) {
                        begin = first.sample;
                        end = last.sample;
                        sampled = true;
                    }
                }
            }
            code = nullptr;
        }
        if (work.exhausted())
            detail = rgn::MovementStatus::workLimit;
        else if (memory.exhausted())
            detail = rgn::MovementStatus::memoryLimit;
        else if (memory.allocationFailed())
            detail = rgn::MovementStatus::allocationFailure;
        if (Call::current()->failed()) {
            detail = rgn::MovementStatus::callbackFailure;
            code = nullptr;
        }
        sampled = sampled && detail == rgn::MovementStatus::ready;
        const auto output = construct(
            *env,
            "rgn/internal/jni/navigation/execution/NativeExecution$Samples",
            "(Lrgn/support/Status;Lrgn/movement/MovementStatus;JJLjava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;)V",
            code ? status(*env, code) : movement::publicStatus(*env, detail),
            movement::movementStatus(*env, detail),
            static_cast<jlong>(work.used()),
            static_cast<jlong>(memory.peak()),
            optional(*env, sampled ? movement::sample(*env, begin) : nullptr),
            optional(*env, sampled ? movement::sample(*env, end) : nullptr),
            optional(*env, Call::current()->cause()));
        Call::current()->resultOwnsCause(Call::current()->cause());
        return output;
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
