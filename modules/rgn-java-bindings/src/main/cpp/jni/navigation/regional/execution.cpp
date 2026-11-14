// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../plan/plan.h"
#include <algorithm>
#include <bit>
#include "../execution/values.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_plan_NativePlan.h"

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace execution = navigation::execution;
JNIEXPORT jlong JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_regionalBytesValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jlong>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        return owner.execution ? owner.execution->regionalResidentBytes()
                               : owner.value->regionalResidentBytes();
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_regionalFrontierValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        const auto frontier = owner.execution ? owner.execution->regionalFrontier() : std::nullopt;
        return optional(
            *env,
            frontier ? construct(*env,
                                 "rgn/navigation/execution/MovementExecution$RegionalFrontier",
                                 "(Lrgn/support/Revision;Z)V",
                                 movement::revision(*env, frontier->permit),
                                 static_cast<jboolean>(frontier->recoveryNeeded))
                     : nullptr);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_stageRegionalValue(
    JNIEnv* env, jclass, jlong handle, jobject input, jobject permit, jlong maximumBytes) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        auto& successor = readPeer<navigation::PlanPeer>(
            *env, input, "rgn/internal/jni/navigation/plan/NativePlan");
        if (&owner == &successor || !owner.execution || successor.execution)
            return movement::movementStatus(*env, rgn::MovementStatus::refused);
        owner.begin();
        successor.begin();
        // Two sequence roots suffice for the kernel's current/staged windows.
        // Sweep only actual zero-resident roots: O(1) time/storage, no graph scan,
        // copied plan, payload directory or budget renewal. Shared_ptr/allocator
        // bookkeeping is excluded from the native payload counters.
        for (auto& root : owner.regionalMemory)
            if (root && root->resident() == 0)
                root.reset();
        auto slot = std::find(owner.regionalMemory.begin(), owner.regionalMemory.end(), nullptr);
        if (slot == owner.regionalMemory.end())
            return movement::movementStatus(*env, rgn::MovementStatus::memoryLimit);
        const auto result = successor.value->stageRegional(
            *owner.execution, movement::readRevision(*env, permit), navigation::size(maximumBytes));
        if (result == rgn::MovementStatus::ready)
            *slot = successor.memoryOwner;
        return movement::movementStatus(*env, result);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_regionalContinuationValue(
    JNIEnv* env, jclass, jlong handle, jobject observation, jobject permit) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        owner.begin();
        if (!owner.execution)
            return execution::result(*env, execution::view(owner.execution), {});
        const auto proposal = owner.execution->proposeRegionalContinuation(
            movement::readObservation(*env, observation), movement::readRevision(*env, permit));
        return execution::result(*env,
                                 execution::view(owner.execution),
                                 proposal.update,
                                 proposal.command ? &*proposal.command : nullptr);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_regionalStopValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = navigation::planPeer(handle);
        const auto stopped = owner.execution && owner.regionalDestination
                                 ? owner.execution->stopped()
                                 : std::nullopt;
        return optional(
            *env,
            stopped ? construct(*env,
                                "rgn/navigation/execution/MovementExecution$RegionalStop",
                                "(Lrgn/movement/Observation;JJ)V",
                                movement::observation(*env, *stopped),
                                std::bit_cast<jlong>(owner.regionalDestination->topologyIdentity),
                                std::bit_cast<jlong>(owner.regionalDestination->state.value))
                    : nullptr);
    });
}
