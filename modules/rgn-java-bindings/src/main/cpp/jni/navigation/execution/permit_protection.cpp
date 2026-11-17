// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "permit_protection.h"
#include "access.h"
#include "../../movement/values.h"
#include "permit_controls.h"
#include "rgn_internal_jni_coordination_NativePermitProtection.h"
#include <array>
#include <bit>

namespace rgn_java::jni::navigation::execution {
namespace {
PermitPeer& protection(jlong handle) {
    return *reinterpret_cast<PermitPeer*>(static_cast<std::uintptr_t>(handle));
}
[[noreturn]] void failure(JNIEnv& env, const char* outcome) {
    env.Throw(static_cast<jthrowable>(
        construct(env,
                  "rgn/navigation/execution/MovementExecution$ExecutionException",
                  "(Lrgn/support/Status;Ljava/lang/Throwable;)V",
                  status(env, outcome),
                  static_cast<jobject>(nullptr))));
    throw JavaException{};
}
jobject optionalDouble(JNIEnv& env, std::optional<double> value) {
    const auto type = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto method = checked(env,
                                env.GetStaticMethodID(type,
                                                      value ? "of" : "empty",
                                                      value ? "(D)Ljava/util/OptionalDouble;"
                                                            : "()Ljava/util/OptionalDouble;"));
    const auto output = checked(env,
                                value ? env.CallStaticObjectMethod(type, method, *value)
                                      : env.CallStaticObjectMethod(type, method));
    env.DeleteLocalRef(type);
    return output;
}
jobject report(JNIEnv& env, const PermitPeer& owner, jobject status, std::uint64_t work = 0) {
    constexpr std::array states{"IDLE", "OFFERED", "COMMITTED", "RETIRING"};
    const auto until = owner.value.protectedUntil();
    return construct(
        env,
        "rgn/coordination/PermitProtection$Report",
        "(Lrgn/support/Status;Lrgn/coordination/PermitProtection$State;Ljava/util/OptionalDouble;J)V",
        status,
        enumValue(env,
                  "rgn/coordination/PermitProtection$State",
                  states.at(static_cast<std::size_t>(owner.value.state())),
                  "Lrgn/coordination/PermitProtection$State;"),
        optionalDouble(env, until),
        static_cast<jlong>(work));
}
jobject report(JNIEnv& env,
               const PermitPeer& owner,
               rgn::MovementStatus status = rgn::MovementStatus::ready,
               std::uint64_t work = 0) {
    return report(env, owner, movement::publicStatus(env, status), work);
}
const rgn::MovementCommand*
effect(JNIEnv& env, const View& view, jobject revision, jlong sequence, const char*& refusal) {
    const auto key = movement::readRevision(env, revision);
    if (!key.identity || !key.revision || !sequence) {
        refusal = "INVALID";
        return nullptr;
    }
    if (!view.pending) {
        refusal = "ABSENT";
        return nullptr;
    }
    if (view.pending->execution() != key
        || view.pending->sequence() != std::bit_cast<std::uint64_t>(sequence)) {
        refusal = "STALE";
        return nullptr;
    }
    return view.pending;
}
}
}
using namespace rgn_java::jni;
namespace execution = rgn_java::jni::navigation::execution;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_coordination_NativePermitProtection_controlsValue(JNIEnv* env, jclass) {
    return invoke<jobject>(*env, [&] {
        return generated::copyValue(*env, execution::PermitControls{sizeof(execution::PermitPeer)});
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativePermitProtection_createValue(
    JNIEnv* env, jclass, jlong identity, jlong bytes) {
    return invoke<jobject>(*env, [&]() -> jobject {
        if (!identity)
            throw std::invalid_argument("Invalid registration identity");
        if (navigation::size(bytes) < sizeof(execution::PermitPeer))
            execution::failure(*env, "MEMORY_LIMIT");
        try {
            auto peer =
                std::make_unique<execution::PermitPeer>(std::bit_cast<std::uint64_t>(identity));
            return publishPeer(*env, std::move(peer), [&](jlong handle) {
                return construct(
                    *env, "rgn/internal/jni/coordination/NativePermitProtection", "(J)V", handle);
            });
        } catch (const std::bad_alloc&) {
            execution::failure(*env, "ALLOCATION_FAILURE");
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativePermitProtection_readValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env,
                           [&] { return execution::report(*env, execution::protection(handle)); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativePermitProtection_offerValue(
    JNIEnv* env, jclass, jlong handle, jobject permit, jobject observation) {
    return invoke<jobject>(*env, [&] {
        auto& owner = execution::protection(handle);
        Record input(*env, permit);
        const auto value = execution::readPhasePermitHeader(*env, input);
        if (!value.population.identity || !value.population.revision || !value.frame.identity
            || !value.frame.revision)
            return execution::report(*env, owner, rgn::MovementStatus::invalidInput);
        return execution::report(
            *env, owner, owner.value.offer(value, movement::readObservation(*env, observation)));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativePermitProtection_revokeValue(
    JNIEnv* env, jclass, jlong handle, jobject revision) {
    return invoke<jobject>(*env, [&] {
        auto& owner = execution::protection(handle);
        return execution::report(
            *env, owner, owner.value.revoke(movement::readRevision(*env, revision)));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_coordination_NativePermitProtection_commitValue(JNIEnv* env,
                                                                      jclass,
                                                                      jlong handle,
                                                                      jobject executionOwner,
                                                                      jobject revision,
                                                                      jlong sequence,
                                                                      jobject observation,
                                                                      jlong maximumWork) {
    return invoke<jobject>(*env, [&] {
        return execution::detail::withOwner(*env, executionOwner, [&](auto& authority) {
            auto& owner = execution::protection(handle);
            const char* refusal{};
            const auto* command = execution::effect(
                *env, execution::detail::currentView(authority), revision, sequence, refusal);
            if (!command)
                return execution::report(*env, owner, status(*env, refusal));
            // O(1) native borrow/update, O(1) stack; no owner/command copy or pointer
            // directory. The explicit registration cap is not the movement grant.
            rgn::WorkBudget work(navigation::size(maximumWork));
            const auto result =
                owner.value.commit(*command, movement::readObservation(*env, observation), work);
            return execution::report(*env, owner, result, work.used());
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_coordination_NativePermitProtection_matchesValue(JNIEnv* env,
                                                                       jclass,
                                                                       jlong handle,
                                                                       jobject executionOwner,
                                                                       jobject revision,
                                                                       jlong sequence,
                                                                       jobject observation) {
    return invoke<jobject>(*env, [&] {
        return execution::detail::withOwner(*env, executionOwner, [&](const auto& authority) {
            const auto& owner = execution::protection(handle);
            const char* refusal{};
            const auto* command = execution::effect(
                *env, execution::detail::currentView(authority), revision, sequence, refusal);
            if (!command)
                return execution::report(*env, owner, status(*env, refusal));
            // O(1) synchronous borrow and fixed metadata check. No retained
            // state, work renewal or physical effect; Java report allocation is separate.
            const auto matches =
                owner.value.matches(*command, movement::readObservation(*env, observation));
            return execution::report(
                *env, owner, matches ? rgn::MovementStatus::ready : rgn::MovementStatus::refused);
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_coordination_NativePermitProtection_completeValue(JNIEnv* env,
                                                                        jclass,
                                                                        jlong handle,
                                                                        jobject executionOwner,
                                                                        jobject revision,
                                                                        jlong sequence,
                                                                        jobject observation,
                                                                        jdouble position,
                                                                        jdouble velocity) {
    return invoke<jobject>(*env, [&] {
        return execution::detail::withOwner(*env, executionOwner, [&](auto& authority) {
            auto& owner = execution::protection(handle);
            const char* refusal{};
            const auto* command = execution::effect(
                *env, execution::detail::currentView(authority), revision, sequence, refusal);
            if (!command)
                return execution::report(*env, owner, status(*env, refusal));
            const auto endpoint = movement::readObservation(*env, observation);
            const bool completed = owner.value.complete(*command, endpoint, position, velocity);
            return execution::report(
                *env, owner, completed ? rgn::MovementStatus::ready : rgn::MovementStatus::refused);
        });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativePermitProtection_stopValue(
    JNIEnv* env, jclass, jlong handle, jobject executionOwner, jobject receipt) {
    return invoke<jobject>(*env, [&] {
        return execution::detail::withOwner(*env, executionOwner, [&](auto& authority) {
            auto& owner = execution::protection(handle);
            const auto received = execution::readReceipt(*env, receipt);
            const auto view = execution::detail::currentView(authority);
            if (!view.pending)
                return execution::report(*env, owner, status(*env, "ABSENT"));
            if (view.pending->execution() != received.execution
                || view.pending->sequence() != received.sequence)
                return execution::report(*env, owner, status(*env, "STALE"));
            const bool completed = owner.value.completeInterruption(*view.pending, received);
            return execution::report(
                *env, owner, completed ? rgn::MovementStatus::ready : rgn::MovementStatus::refused);
        });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativePermitProtection_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& owner = execution::protection(handle);
        if (owner.value.protectedUntil())
            return status(*env, "AUTHORITY_UNRESOLVED");
        if (owner.value.state() != rgn::CoordinationPermitState::idle)
            return status(*env, "REFUSED");
        const auto ready = status(*env, "READY");
        delete &owner;
        return ready;
    });
}
