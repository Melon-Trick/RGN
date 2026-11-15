// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "publication.h"
#include "../execution/values.h"
#include <bit>
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_plan_NativePlan.h"
#include "rgn_internal_jni_navigation_context_NativeAgentRequest.h"

namespace rgn_java::jni::navigation {
PlanPeer& planPeer(jlong handle) {
    return *reinterpret_cast<PlanPeer*>(static_cast<std::uintptr_t>(handle));
}
namespace {
jobject
report(JNIEnv& env, rgn::NavigationProblem issue, const PlanPeer* value, bool opening = false) {
    reserveLocals(env);
    const auto cause = Call::current()->cause();
    const auto native =
        value && value->value ? std::optional{value->value->report()} : std::nullopt;
    if (native)
        issue = native->problem;
    auto outcome = opening || !native ? statusValue(env, issue) : statusValue(env, *native);
    if (cause)
        outcome = status(env, "CALLBACK_FAILURE");
    else if (value && value->work.exhausted())
        outcome = status(env, "WORK_LIMIT");
    else if (value && value->memory.exhausted())
        outcome = status(env, "MEMORY_LIMIT");
    else if (value && value->memory.allocationFailed()
             && issue.issue != rgn::NavigationIssue::memoryLimit)
        outcome = status(env, "ALLOCATION_FAILURE");
    return construct(
        env,
        "rgn/internal/jni/navigation/plan/NativePlan$Report",
        "(Lrgn/support/Status;Lrgn/internal/jni/navigation/NavigationValues$Problem;JJJJLjava/util/Optional;Ljava/util/Optional;)V",
        outcome,
        problem(env, issue),
        static_cast<jlong>(value ? value->work.used() : 0),
        static_cast<jlong>(PlanPeer::controlBytes()),
        static_cast<jlong>(value ? value->memory.resident() : 0),
        static_cast<jlong>(value ? value->memory.peak() : 0),
        optional(env, native ? snapshot(env, *native) : nullptr),
        optional(env, cause));
}
}
jobject publishPlan(JNIEnv& env, rgn::NavigationProblem issue, std::unique_ptr<PlanPeer> value) {
    return publishProjectedPlan(env, issue, std::move(value), {});
}
jobject publishProjectedPlan(JNIEnv& env,
                             rgn::NavigationProblem issue,
                             std::unique_ptr<PlanPeer> value,
                             PlanProjection projection) {
    const auto cause = Call::current()->cause();
    const auto facts = report(env, issue, value.get(), true);
    const bool admitted = value && (value->value || value->direct) && !cause
                          && !value->work.exhausted() && !value->memory.exhausted()
                          && !value->memory.allocationFailed();
    const auto finish = [&](jobject owner) {
        const auto build =
            construct(env,
                      "rgn/internal/jni/navigation/plan/NativePlan$Build",
                      "(Lrgn/internal/jni/navigation/plan/NativePlan$Report;Ljava/util/Optional;)V",
                      facts,
                      optional(env, owner));
        return projection.wrap ? projection.wrap(env, projection.context, build) : build;
    };
    const auto output =
        admitted
            ? publishPeer(
                  env,
                  std::move(value),
                  [&](jlong address) {
                      return finish(construct(
                          env, "rgn/internal/jni/navigation/plan/NativePlan", "(J)V", address));
                  })
            : finish(nullptr);
    Call::current()->resultOwnsCause(cause);
    return output;
}
namespace {
jobject ownedReport(JNIEnv& env, PlanPeer& value) {
    const auto cause = Call::current()->cause();
    const auto output = report(env, {}, &value);
    Call::current()->resultOwnsCause(cause);
    return output;
}
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace execution = rgn_java::jni::navigation::execution;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_context_NativeAgentRequest_openValue(
    JNIEnv* env, jclass, jlong handle, jobject revision, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounded(*env, limits);
        if (navigation::size(bounded.wide("maximumHandleBytes"))
            < navigation::PlanPeer::controlBytes())
            return navigation::publishPlan(*env, {rgn::NavigationIssue::memoryLimit});
        const auto& request = navigation::requestPeer(handle);
        auto input =
            std::make_unique<navigation::PlanPeer>(request.current,
                                                   navigation::size(bounded.wide("work")),
                                                   navigation::size(bounded.wide("maximumBytes")));
        if (!input->work.consume(navigation::size(bounded.wide("consumedWork"))))
            return navigation::publishPlan(
                *env, {rgn::NavigationIssue::workLimit}, std::move(input));
        if (input->world)
            input->world->reset();
        auto opened =
            request.value.open(movement::readRevision(*env, revision), input->work, input->memory);
        input->value = std::move(opened.plan);
        return navigation::publishPlan(*env, opened.problem, std::move(input));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_reportValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(
        *env, [&] { return navigation::ownedReport(*env, navigation::planPeer(handle)); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_advanceValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumExpansions) {
    return invoke<jobject>(*env, [&] {
        auto& value = navigation::planPeer(handle);
        if (value.world)
            value.world->reset();
        const auto maximum = navigation::size(maximumExpansions);
        if (value.value)
            value.value->advance(maximum);
        return navigation::ownedReport(*env, value);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_cancelValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& value = navigation::planPeer(handle);
        if (!value.value)
            return navigation::report(*env, {rgn::NavigationIssue::unsupported}, &value);
        value.value->cancel();
        return navigation::ownedReport(*env, value);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_compositionValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto& owner = navigation::planPeer(handle);
        const auto statistics =
            owner.value ? owner.value->report().sourceComposition : std::nullopt;
        if (!statistics)
            return optional(*env, nullptr);
        return optional(*env, navigation::compositionStatistics(*env, *statistics));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_sequenceValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        return navigation::preparedSequence(*env, navigation::planPeer(handle).prepared());
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_phaseValue(JNIEnv* env,
                                                                                      jclass,
                                                                                      jlong handle,
                                                                                      jlong index) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        return navigation::preparedPhase(
            *env, navigation::planPeer(handle).prepared(), navigation::size(index));
    });
}
JNIEXPORT jboolean JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_destroyValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jboolean>(*env, [&]() -> jboolean {
        auto& owner = navigation::planPeer(handle);
        if (!execution::released(execution::view(owner.execution)))
            return JNI_FALSE;
        delete &owner;
        return JNI_TRUE;
    });
}
