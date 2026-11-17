// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../execution/access.h"
#include "repair.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_execution_NativeExecution.h"
#include <rgn/motion/avoidance.h>
#include <algorithm>
#include <bit>

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace execution = navigation::execution;
namespace owner_access = execution::detail;
namespace {
[[noreturn]] void invalidRole(JNIEnv& env) {
    const auto error = construct(env,
                                 "rgn/navigation/execution/MovementExecution$ExecutionException",
                                 "(Lrgn/support/Status;Ljava/lang/Throwable;)V",
                                 status(env, "INVALID"),
                                 nullptr);
    env.Throw(static_cast<jthrowable>(error));
    throw JavaException{};
}
}
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_execution_NativeExecution_regionalBytesValue(JNIEnv* env,
                                                                              jclass,
                                                                              jobject source) {
    return invoke<jlong>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) -> jlong {
            using Owner = std::remove_reference_t<decltype(owner)>;
            if constexpr (std::is_same_v<Owner, navigation::SessionPeer>) {
                // NavigationSession does not own a transferable regional window.
                // Preserve the public C25 role restriction, rather than inventing
                // a zero payload or an unsupported native algorithm.
                invalidRole(*env);
            } else {
                if (const auto& value = owner_access::slot(owner))
                    return value->regionalResidentBytes();
                if constexpr (std::is_same_v<Owner, navigation::PlanPeer>) {
                    if (owner.regionalAttempt)
                        return owner.regionalAttempt->value.regionalResidentBytes();
                    return owner.value ? owner.value->regionalResidentBytes() : 0;
                }
                invalidRole(*env);
            }
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeExecution_regionalFrontierValue(JNIEnv* env,
                                                                                 jclass,
                                                                                 jobject source) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) -> jobject {
            if constexpr (std::is_same_v<std::remove_reference_t<decltype(owner)>,
                                         navigation::SessionPeer>) {
                invalidRole(*env);
            } else {
                const auto& value = owner_access::slot(owner);
                const auto frontier = value ? value->regionalFrontier() : std::nullopt;
                return optional(
                    *env,
                    frontier
                        ? construct(*env,
                                    "rgn/navigation/execution/MovementExecution$RegionalFrontier",
                                    "(Lrgn/support/Revision;Z)V",
                                    movement::revision(*env, frontier->permit),
                                    static_cast<jboolean>(frontier->recoveryNeeded))
                        : nullptr);
            }
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeExecution_stageRegionalValue(
    JNIEnv* env,
    jclass,
    jobject source,
    jobject input,
    jobject permit,
    jlong maximumBytes,
    jboolean coordinated) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) -> jobject {
            if constexpr (std::is_same_v<std::remove_reference_t<decltype(owner)>,
                                         navigation::SessionPeer>) {
                invalidRole(*env);
            } else {
                // The existing owner scope also rejects self-transfer as a
                // nested loan. No alternate identity/lifetime check is added.
                auto& successor = readPeer<navigation::PlanPeer>(
                    *env, input, "rgn/internal/jni/navigation/plan/NativePlan");
                OwnerScope scope(*env, input);
                auto& value = owner_access::slot(owner);
                if (!value || successor.execution || !successor.value)
                    return movement::movementStatus(*env, rgn::MovementStatus::refused);
                owner.begin();
                successor.begin();
                // Two sequence roots suffice for current/staged windows. Sweep
                // actual zero-resident roots: O(1) time/retained storage, no graph
                // scan, copied plan, payload directory or work renewal. Standard
                // shared_ptr/allocator metadata and VM costs are separate.
                for (auto& root : owner.regionalMemory)
                    if (root && root->resident() == 0)
                        root.reset();
                auto slot =
                    std::find(owner.regionalMemory.begin(), owner.regionalMemory.end(), nullptr);
                if (slot == owner.regionalMemory.end())
                    return movement::movementStatus(*env, rgn::MovementStatus::memoryLimit);
                const auto revision = movement::readRevision(*env, permit);
                const auto bytes = navigation::size(maximumBytes);
                const auto result =
                    coordinated == JNI_TRUE
                        ? successor.value->stageCoordinatedRegional(*value, revision, bytes)
                        : successor.value->stageRegional(*value, revision, bytes);
                if (result == rgn::MovementStatus::ready)
                    *slot = successor.memoryOwner;
                return movement::movementStatus(*env, result);
            }
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeExecution_regionalContinuationValue(
    JNIEnv* env,
    jclass,
    jobject source,
    jobject observation,
    jobject permit,
    jobject coordination) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) -> jobject {
            if constexpr (std::is_same_v<std::remove_reference_t<decltype(owner)>,
                                         navigation::SessionPeer>) {
                invalidRole(*env);
            } else {
                owner.begin();
                auto& value = owner_access::slot(owner);
                if (!value)
                    return execution::result(*env, owner_access::currentView(owner), {});
                const auto observed = movement::readObservation(*env, observation);
                const auto proposal = [&] {
                    if (!coordination)
                        return value->proposeRegionalContinuation(
                            observed, movement::readRevision(*env, permit));
                    Record header(*env, coordination);
                    const auto renewed =
                        permit ? std::optional{movement::readRevision(*env, permit)} : std::nullopt;
                    return value->proposeCoordinatedRegionalContinuation(
                        observed, execution::readPhasePermitHeader(*env, header), renewed);
                }();
                return execution::result(*env,
                                         owner_access::currentView(owner),
                                         proposal.update,
                                         proposal.command ? &*proposal.command : nullptr);
            }
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeExecution_regionalStopValue(JNIEnv* env,
                                                                             jclass,
                                                                             jobject source) {
    return invoke<jobject>(*env, [&] {
        return owner_access::withOwner(*env, source, [&](auto& owner) -> jobject {
            if constexpr (std::is_same_v<std::remove_reference_t<decltype(owner)>,
                                         navigation::PlanPeer>) {
                const auto stopped = owner.execution && owner.regionalDestination
                                         ? owner.execution->stopped()
                                         : std::nullopt;
                return optional(
                    *env,
                    stopped ? construct(
                                  *env,
                                  "rgn/navigation/execution/MovementExecution$RegionalStop",
                                  "(Lrgn/movement/Observation;JJ)V",
                                  movement::observation(*env, *stopped),
                                  std::bit_cast<jlong>(owner.regionalDestination->topologyIdentity),
                                  std::bit_cast<jlong>(owner.regionalDestination->state.value))
                            : nullptr);
            } else {
                // These owners never capture an abstract regional destination.
                // An applied physical stop alone cannot manufacture that provenance.
                return optional(*env, nullptr);
            }
        });
    });
}
