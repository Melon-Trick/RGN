// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include <bit>
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_plan_NativePlan.h"
#include "rgn_internal_jni_navigation_context_NativeAgentRequest.h"

namespace rgn_java::jni::navigation {
namespace {
PlanPeer& peer(jlong handle) {
    return *reinterpret_cast<PlanPeer*>(static_cast<std::uintptr_t>(handle));
}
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
    else if (value && value->memory.allocationFailed())
        outcome = status(env, "ALLOCATION_FAILURE");
    return construct(
        env,
        "rgn/internal/jni/navigation/plan/NativePlan$Report",
        "(Lrgn/support/Status;Lrgn/internal/jni/navigation/NavigationValues$Problem;JJJJLjava/util/Optional;Ljava/util/Optional;)V",
        outcome,
        problem(env, issue),
        static_cast<jlong>(value ? value->work.used() : 0),
        static_cast<jlong>(sizeof(PlanPeer)),
        static_cast<jlong>(value ? value->memory.resident() : 0),
        static_cast<jlong>(value ? value->memory.peak() : 0),
        optional(env, native ? snapshot(env, *native) : nullptr),
        optional(env, cause));
}
jobject result(JNIEnv& env, rgn::NavigationProblem issue, std::unique_ptr<PlanPeer> value = {}) {
    const auto cause = Call::current()->cause();
    const auto facts = report(env, issue, value.get(), true);
    const bool admitted = value && value->value && !cause && !value->work.exhausted()
                          && !value->memory.exhausted() && !value->memory.allocationFailed();
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/navigation/plan/NativePlan$Build",
            "(Lrgn/internal/jni/navigation/plan/NativePlan$Report;Ljava/util/Optional;)V",
            facts,
            optional(env, owner));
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
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_context_NativeAgentRequest_openValue(
    JNIEnv* env, jclass, jlong handle, jobject revision, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounded(*env, limits);
        if (navigation::size(bounded.wide("maximumHandleBytes")) < sizeof(navigation::PlanPeer))
            return navigation::result(*env, {rgn::NavigationIssue::memoryLimit});
        auto input =
            std::make_unique<navigation::PlanPeer>(navigation::requestPeer(handle),
                                                   navigation::size(bounded.wide("work")),
                                                   navigation::size(bounded.wide("maximumBytes")));
        if (input->world)
            input->world->reset();
        auto opened =
            input->input.open(movement::readRevision(*env, revision), input->work, input->memory);
        input->value = std::move(opened.plan);
        return navigation::result(*env, opened.problem, std::move(input));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_reportValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env,
                           [&] { return navigation::ownedReport(*env, navigation::peer(handle)); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_advanceValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumExpansions) {
    return invoke<jobject>(*env, [&] {
        auto& value = navigation::peer(handle);
        if (value.world)
            value.world->reset();
        value.value->advance(navigation::size(maximumExpansions));
        return navigation::ownedReport(*env, value);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_cancelValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& value = navigation::peer(handle);
        value.value->cancel();
        return navigation::ownedReport(*env, value);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_compositionValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto statistics = navigation::peer(handle).value->report().sourceComposition;
        if (!statistics)
            return optional(*env, nullptr);
        const auto& value = *statistics;
        return optional(*env,
                        construct(*env,
                                  "rgn/navigation/context/NavigationSourceComposition$Statistics",
                                  "(JJJJJJ)V",
                                  static_cast<jlong>(value.work),
                                  static_cast<jlong>(value.ports),
                                  static_cast<jlong>(value.transfers),
                                  static_cast<jlong>(value.retainedBytes),
                                  static_cast<jlong>(value.peakRetainedBytes),
                                  static_cast<jlong>(value.peakScratchBytes)));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_sequenceValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto* value = navigation::peer(handle).value->prepared();
        if (!value)
            return optional(*env, nullptr);
        const auto& input = value->request();
        return optional(
            *env,
            construct(
                *env,
                "rgn/internal/jni/navigation/plan/NativePlan$Sequence",
                "(Lrgn/support/Revision;Lrgn/support/Revision;Ljava/util/Optional;Lrgn/movement/State;Lrgn/movement/State;JJDD)V",
                movement::revision(*env, value->revision()),
                movement::revision(*env, value->sourceRevision()),
                optional(*env,
                         value->queryRevision() ? movement::revision(*env, *value->queryRevision())
                                                : nullptr),
                movement::state(*env, input.initial),
                movement::state(*env, input.terminal),
                std::bit_cast<jlong>(input.body.value),
                static_cast<jlong>(value->phases().size()),
                value->duration(),
                value->cost()));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_phaseValue(JNIEnv* env,
                                                                                      jclass,
                                                                                      jlong handle,
                                                                                      jlong index) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto* sequence = navigation::peer(handle).value->prepared();
        const auto position = navigation::size(index);
        if (!sequence || position >= sequence->phases().size())
            return optional(*env, nullptr);
        const auto& value = sequence->phases()[position];
        return optional(*env,
                        construct(*env,
                                  "rgn/internal/jni/navigation/plan/NativePlan$PreparedPhase",
                                  "(Lrgn/movement/MovementModel$Candidate;DD)V",
                                  movement::candidate(*env, value.candidate),
                                  value.begin,
                                  value.end));
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_destroyValue(JNIEnv* env,
                                                                                     jclass,
                                                                                     jlong handle) {
    invoke<bool>(*env, [&] {
        delete &navigation::peer(handle);
        return true;
    });
}
