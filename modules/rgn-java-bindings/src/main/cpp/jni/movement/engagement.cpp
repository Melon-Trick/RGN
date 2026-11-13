// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "engagement.h"
#include "values.h"
#include "../geometry/values.h"
#include "rgn_internal_jni_movement_NativeEngagement.h"
#include <rgn/support/quota_resource.h>
#include <limits>

namespace rgn_java::jni::movement {
namespace {
EngagementPeer& peer(jlong handle) {
    return *reinterpret_cast<EngagementPeer*>(static_cast<std::uintptr_t>(handle));
}
std::size_t size(jlong value) {
    if (value < 0 || static_cast<std::uint64_t>(value) > std::numeric_limits<std::size_t>::max())
        throw std::invalid_argument("Invalid engagement limit");
    return static_cast<std::size_t>(value);
}
jobject info(JNIEnv& env, const EngagementPeer& owner) {
    return construct(env,
                     "rgn/internal/jni/movement/NativeEngagement$Info",
                     "(Lrgn/movement/Observation;JDJ)V",
                     observation(env, owner.value.observation()),
                     std::bit_cast<jlong>(owner.value.receiptSequence()),
                     owner.value.remaining(),
                     static_cast<jlong>(sizeof(EngagementPeer)));
}
}
jobject
captureEngagement(JNIEnv& env, std::optional<rgn::MovementEngagement> value, std::size_t bytes) {
    const auto finish = [&](const char* code, jobject owner) {
        return construct(env,
                         "rgn/internal/jni/movement/NativeEngagement$Build",
                         "(Lrgn/support/Status;JLjava/util/Optional;)V",
                         status(env, code),
                         static_cast<jlong>(sizeof(EngagementPeer)),
                         optional(env, owner));
    };
    if (!value)
        return finish("ABSENT", nullptr);
    if (bytes < sizeof(EngagementPeer))
        return finish("MEMORY_LIMIT", nullptr);
    // O(1) native facts/model owner, no plan/world/grant capture or geometry copy.
    // Shared model/program, JVM and allocator metadata are excluded from control.
    return publishPeer(
        env,
        std::make_unique<EngagementPeer>(EngagementPeer{std::move(*value)}),
        [&](jlong address) {
            return finish(
                "READY",
                construct(env, "rgn/internal/jni/movement/NativeEngagement", "(J)V", address));
        });
}
}
using namespace rgn_java::jni;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_NativeEngagement_inspectValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] { return movement::info(*env, movement::peer(handle)); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeEngagement_boundsValue(
    JNIEnv* env, jclass, jlong handle, jdouble begin, jdouble end, jobject limits) {
    return invoke<jobject>(*env, [&] {
        checked(*env, env->EnsureLocalCapacity(96) == JNI_OK ? jboolean{true} : jboolean{false});
        Record bounded(*env, limits);
        rgn::WorkBudget work(movement::size(bounded.wide("work")));
        rgn::QuotaResource memory(movement::size(bounded.wide("scratchBytes")),
                                  *std::pmr::new_delete_resource());
        rgn::MovementBoundsResult result{rgn::MovementStatus::callbackFailure, {}};
        try {
            std::pmr::monotonic_buffer_resource scratch(&memory);
            rgn::WorkContext context{work, scratch};
            result = movement::peer(handle).value.bounds(begin, end, context);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            result.status = rgn::MovementStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            result.status = rgn::MovementStatus::allocationFailure;
        }
        if (work.exhausted())
            result.status = rgn::MovementStatus::workLimit;
        else if (memory.exhausted())
            result.status = rgn::MovementStatus::memoryLimit;
        else if (memory.allocationFailed())
            result.status = rgn::MovementStatus::allocationFailure;
        if (Call::current()->failed())
            result.status = rgn::MovementStatus::callbackFailure;
        const auto output = construct(
            *env,
            "rgn/internal/jni/movement/NativeEngagement$Query",
            "(Lrgn/support/Status;Lrgn/movement/MovementStatus;JJLjava/util/Optional;Ljava/util/Optional;)V",
            movement::publicStatus(*env, result.status),
            movement::movementStatus(*env, result.status),
            static_cast<jlong>(work.used()),
            static_cast<jlong>(memory.peak()),
            optional(*env,
                     result.status == rgn::MovementStatus::ready && result.bounds
                         ? geometry::bounds(*env, *result.bounds)
                         : nullptr),
            optional(*env, Call::current()->cause()));
        Call::current()->resultOwnsCause(Call::current()->cause());
        return output;
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_movement_NativeEngagement_destroyValue(JNIEnv* env,
                                                                                    jclass,
                                                                                    jlong handle) {
    invoke<bool>(*env, [&] {
        delete &movement::peer(handle);
        return true;
    });
}
