// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "publication.h"
#include "../execution/values.h"
#include "../regional/repair.h"
#include <bit>
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_plan_NativePlan.h"
#include "rgn_internal_jni_navigation_context_NativeAgentRequest.h"

namespace rgn_java::jni::navigation {
PlanPeer::PlanPeer(std::shared_ptr<movement::World> current,
                   std::uint64_t maximumWork,
                   std::size_t maximumBytes,
                   std::pmr::memory_resource& upstream,
                   std::shared_ptr<rgn::WorkBudget> shared)
    : world(std::move(current)), localWork(maximumWork), sharedWork(std::move(shared)),
      work(sharedWork ? *sharedWork : localWork),
      memoryOwner(std::make_shared<rgn::QuotaResource>(maximumBytes, upstream)),
      memory(*memoryOwner) {}

PlanPeer::~PlanPeer() = default;

PlanPeer& planPeer(jlong handle) {
    return *reinterpret_cast<PlanPeer*>(static_cast<std::uintptr_t>(handle));
}
void PlanPeer::settleRegionalAttempt() noexcept {
    if (!regionalAttempt)
        return;
    // Releasing this transient view leaves only the cumulative grant pinned
    // by the prepared plan. O(1) control, no route/path ownership transferred.
    if (auto prepared = regionalAttempt->value.takePlan()) {
        value = std::move(prepared);
        regionalAttempt.reset();
    }
}
namespace {
std::optional<rgn::NavigationReport> nativeReport(const PlanPeer* value) {
    return value && value->regionalAttempt ? std::optional{value->regionalAttempt->value.report()}
           : value && value->value         ? std::optional{value->value->report()}
                                           : std::nullopt;
}
jobject reportOutcome(JNIEnv& env,
                      rgn::NavigationProblem issue,
                      const PlanPeer* value,
                      const std::optional<rgn::NavigationReport>& native,
                      bool opening,
                      jthrowable cause) {
    if (cause)
        return status(env, "CALLBACK_FAILURE");
    if (value && value->work.exhausted())
        return status(env, "WORK_LIMIT");
    if (value && value->memory.exhausted())
        return status(env, "MEMORY_LIMIT");
    if (value && value->memory.allocationFailed()
        && issue.issue != rgn::NavigationIssue::memoryLimit)
        return status(env, "ALLOCATION_FAILURE");
    return !native || (opening && !value->regionalAttempt) ? statusValue(env, issue)
                                                           : statusValue(env, *native);
}
jobject report(JNIEnv& env,
               rgn::NavigationProblem issue,
               const PlanPeer* value,
               const std::optional<rgn::NavigationReport>& native = {},
               bool opening = false) {
    reserveLocals(env);
    const auto cause = Call::current()->cause();
    if (native)
        issue = native->problem;
    return construct(
        env,
        "rgn/internal/jni/navigation/plan/NativePlan$Report",
        "(Lrgn/support/Status;Lrgn/internal/jni/navigation/NavigationValues$Problem;JJJJLjava/util/Optional;Ljava/util/Optional;)V",
        reportOutcome(env, issue, value, native, opening, cause),
        problem(env, issue),
        static_cast<jlong>(value ? value->work.used() : 0),
        static_cast<jlong>(
            PlanPeer::controlBytes()
            + (value && value->regionalAttempt ? sizeof(regional::RepairAttempt) : 0)),
        static_cast<jlong>(value ? value->memory.resident() : 0),
        static_cast<jlong>(value ? value->memory.peak() : 0),
        optional(env, native ? snapshot(env, *native) : nullptr),
        optional(env, cause));
}
jobject planBuild(JNIEnv& env, jobject facts, jobject owner) {
    return construct(env,
                     "rgn/internal/jni/navigation/plan/NativePlan$Build",
                     "(Lrgn/internal/jni/navigation/plan/NativePlan$Report;Ljava/util/Optional;)V",
                     facts,
                     optional(env, owner));
}
}
jobject publishPlan(JNIEnv& env, rgn::NavigationProblem issue, std::unique_ptr<PlanPeer> value) {
    return publishProjectedPlan(env, issue, std::move(value), {});
}
jobject publishPlanRefusal(JNIEnv& env, rgn::NavigationProblem issue, const PlanPeer* value) {
    const auto cause = Call::current()->cause();
    const auto output = planBuild(env, report(env, issue, value), nullptr);
    Call::current()->resultOwnsCause(cause);
    return output;
}
jobject publishProjectedPlan(JNIEnv& env,
                             rgn::NavigationProblem issue,
                             std::unique_ptr<PlanPeer> value,
                             PlanProjection projection) {
    const auto native = nativeReport(value.get());
    const auto cause = Call::current()->cause();
    const auto facts = report(env, issue, value.get(), native, true);
    const auto attempt = value && value->regionalAttempt ? native : std::nullopt;
    const bool retainAttempt = attempt
                               && (attempt->phase == rgn::NavigationPhase::planning
                                   || (attempt->phase == rgn::NavigationPhase::failed
                                       && attempt->problem.issue == rgn::NavigationIssue::search
                                       && attempt->search.status == rgn::SearchStatus::noPath));
    const bool admitted = value && (value->value || value->direct || retainAttempt) && !cause
                          && !value->work.exhausted() && !value->memory.exhausted()
                          && !value->memory.allocationFailed();
    const auto finish = [&](jobject owner) {
        const auto build = planBuild(env, facts, owner);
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
    const auto native = nativeReport(&value);
    const auto cause = Call::current()->cause();
    const auto output = report(env, {}, &value, native);
    Call::current()->resultOwnsCause(cause);
    return output;
}
jobject publicReport(JNIEnv& env, PlanPeer& owner, jlong phases, jdouble cost, jdouble duration) {
    reserveLocals(env);
    const auto native = nativeReport(&owner);
    const auto problem = native ? native->problem : rgn::NavigationProblem{};
    const auto cause = Call::current()->cause();
    const auto outcome = reportOutcome(env, problem, &owner, native, false, cause);
    // One crossing and O(1) work/temp space for any path length. Read three
    // scalars from the current sequence or the Java facade's prior copy after
    // transfer. JNI allocation is fixed, including up to two optional states.
    // Native report construction and VM costs are outside that field count.
    if (!cause) {
        if (const auto* sequence = owner.prepared()) {
            phases = static_cast<jlong>(sequence->phases().size());
            cost = sequence->cost();
            duration = sequence->duration();
        } else if (native ? native->phase != rgn::NavigationPhase::ready
                          : !env.IsSameObject(outcome, status(env, "READY"))) {
            phases = 0;
            cost = 0;
            duration = 0;
        }
    }
    const auto result =
        construct(env,
                  "rgn/navigation/NavigationPlan$Report",
                  "(Lrgn/support/Status;JJDDLjava/util/Optional;Z)V",
                  outcome,
                  static_cast<jlong>(owner.work.used()),
                  phases,
                  cost,
                  duration,
                  native ? partialRouteValue(env, native->partialRoute) : optional(env, nullptr),
                  jboolean(native && native->search.incompleteCoverage));
    if (!cause)
        return result;
    const auto failure = static_cast<jthrowable>(
        construct(env,
                  "rgn/navigation/NavigationPlan$PlanningException",
                  "(Lrgn/navigation/NavigationPlan$Report;Ljava/lang/Throwable;)V",
                  result,
                  cause));
    Call::current()->resultOwnsCause(cause);
    env.Throw(failure);
    return nullptr;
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
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        if (owner.regionalAttempt)
            owner.begin();
        return navigation::ownedReport(*env, owner);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_publicReportValue(
    JNIEnv* env, jclass, jlong handle, jlong phases, jdouble cost, jdouble duration) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        if (owner.regionalAttempt)
            owner.begin();
        return navigation::publicReport(*env, owner, phases, cost, duration);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_advanceFrameValue(
    JNIEnv* env, jclass, jlong handle, jlong steps, jlong elapsed) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        const rgn::NavigationFrameLimits limits{navigation::size(steps),
                                                std::chrono::nanoseconds{elapsed}};
        if (owner.world)
            owner.world->reset();
        rgn::NavigationFrameReport frame;
        frame.limits = limits;
        if (owner.regionalAttempt) {
            frame = owner.regionalAttempt->value.advanceFrame(limits);
            owner.settleRegionalAttempt();
        } else if (owner.value)
            frame = owner.value->advanceFrame(limits);
        return navigation::frameResult(*env, navigation::ownedReport(*env, owner), frame);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_advanceValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumExpansions) {
    return invoke<jobject>(*env, [&] {
        auto& value = navigation::planPeer(handle);
        if (value.world)
            value.world->reset();
        const auto maximum = navigation::size(maximumExpansions);
        if (value.regionalAttempt) {
            value.regionalAttempt->value.advance(maximum);
            value.settleRegionalAttempt();
        } else if (value.value)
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
