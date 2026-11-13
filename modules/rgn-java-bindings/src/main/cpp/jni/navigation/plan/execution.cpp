// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "../execution/values.h"
#include "../execution/stop.h"
#include "../following/detail/input.h"
#include "../following/values.h"
#include "../../movement/values.h"
#include "../../movement/engagement.h"
#include "rgn_internal_jni_navigation_plan_NativePlan.h"

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace execution = rgn_java::jni::navigation::execution;
namespace following = rgn_java::jni::navigation::following;
namespace movement = rgn_java::jni::movement;
namespace steering = rgn_java::jni::steering;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_admitValue(
    JNIEnv* env, jclass, jlong handle, jobject revision) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        owner.begin();
        const auto before = owner.work.used();
        rgn::NavigationAdmission result{rgn::NavigationAdmissionStatus::refused, {}};
        if (owner.execution)
            result.status = rgn::NavigationAdmissionStatus::authorityUnresolved;
        else {
            const auto identity = movement::readRevision(*env, revision);
            if (!identity.identity || !identity.revision)
                result.problem.issue = rgn::NavigationIssue::invalidInput;
            else {
                const auto transferred = owner.value->execution(owner.execution, identity);
                const auto report = owner.value->report();
                result.status = transferred ? rgn::NavigationAdmissionStatus::ready
                                : report.phase == rgn::NavigationPhase::ready
                                    ? rgn::NavigationAdmissionStatus::refused
                                    : rgn::NavigationAdmissionStatus::notReady;
                result.problem = report.problem;
                // The slot is authoritative even if a future native refusal
                // happens after transfer. No grant/control is created here.
                result.committed = owner.execution.has_value();
            }
        }
        return execution::admission(
            *env, execution::view(owner.execution), result, owner.work.used() - before, 0);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_followValue(JNIEnv* env,
                                                             jclass,
                                                             jlong handle,
                                                             jobject registry,
                                                             jobject revision,
                                                             jobject input,
                                                             jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        owner.begin();
        auto state = readPeer<steering::RegistryPeer>(
                         *env, registry, "rgn/internal/jni/motion/steering/NativeRegistry")
                         .state;
        Record bounded(*env, limits), values(*env, input);
        rgn::WorkBudget preparation(navigation::size(bounded.wide("work")));
        rgn::QuotaResource memory(navigation::size(bounded.wide("maximumInputBytes")),
                                  *std::pmr::new_delete_resource());
        rgn::NavigationAdmission result{rgn::NavigationAdmissionStatus::refused, {}};
        const auto fail = [&](rgn::NavigationIssue issue, rgn::MovementStatus detail) {
            result.problem.issue = issue;
            result.problem.movement = detail;
        };
        try {
            auto captured = following::readInput(*env,
                                                 owner.value->configuration(),
                                                 owner.value->prepared(),
                                                 state,
                                                 values,
                                                 bounded,
                                                 preparation,
                                                 memory,
                                                 owner.memory);
            result = owner.value->follow(owner.execution,
                                         movement::readRevision(*env, revision),
                                         captured.view(),
                                         preparation);
        } catch (const navigation::detail::PermissionRefusal& error) {
            fail(error.issue, error.detail);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            fail(rgn::NavigationIssue::memoryLimit, rgn::MovementStatus::memoryLimit);
        } catch (const std::bad_alloc&) {
            fail(rgn::NavigationIssue::allocationFailure, rgn::MovementStatus::allocationFailure);
        }
        // Preparation is borrowed by follow only. The nonmovable slot retains
        // the ORIGINAL plan grant/PMR, including post-commit publication failure.
        return following::report(
            *env, execution::view(owner.execution), result, preparation.used(), memory.peak(), 0);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_executionValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto observed = execution::view(navigation::planPeer(handle).execution);
        return execution::result(*env, observed, execution::current(observed));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_proposeValue(
    JNIEnv* env, jclass, jlong handle, jobject observation, jdouble step) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        owner.begin();
        if (!owner.execution)
            return execution::result(*env, execution::view(owner.execution), {});
        const auto proposal =
            owner.execution->propose(movement::readObservation(*env, observation), step);
        return execution::result(*env,
                                 execution::view(owner.execution),
                                 proposal.update,
                                 proposal.command ? &*proposal.command : nullptr);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_acknowledgeValue(
    JNIEnv* env, jclass, jlong handle, jobject receipt) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        owner.begin();
        const auto update =
            owner.execution
                ? std::optional{owner.execution->acknowledge(execution::readReceipt(*env, receipt))}
                : std::nullopt;
        return execution::result(*env, execution::view(owner.execution), update);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_interruptValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        const auto update =
            owner.execution ? std::optional{owner.execution->requestInterruption()} : std::nullopt;
        return execution::result(*env, execution::view(owner.execution), update);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_pendingValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto observed = execution::view(navigation::planPeer(handle).execution);
        return execution::result(*env, observed, execution::current(observed), observed.pending);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_samplePendingValue(
    JNIEnv* env, jclass, jlong handle, jlong sequence, jobject revision, jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        owner.begin();
        const auto observed = execution::view(owner.execution);
        return execution::samples(
            *env, owner.world->value(), observed.pending, sequence, revision, limits);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_engagementValue(
    JNIEnv* env, jclass, jlong handle, jlong bytes) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = navigation::planPeer(handle);
        return movement::captureEngagement(*env,
                                           owner.execution ? owner.execution->engagement()
                                                           : std::nullopt,
                                           navigation::size(bytes));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_stoppedValue(
    JNIEnv* env, jclass, jlong handle, jlong bytes) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = navigation::planPeer(handle);
        return execution::captureStop(
            *env,
            owner.execution ? rgn::NavigationStop::capture(*owner.execution) : std::nullopt,
            navigation::size(bytes));
    });
}
