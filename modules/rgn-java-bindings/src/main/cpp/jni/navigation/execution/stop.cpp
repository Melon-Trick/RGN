// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "stop.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_execution_NativeStop.h"
namespace rgn_java::jni::navigation::execution {
namespace {
StopPeer& peer(jlong handle) {
    return *reinterpret_cast<StopPeer*>(static_cast<std::uintptr_t>(handle));
}
}
jobject captureStop(JNIEnv& env, std::optional<StopProof> value, std::size_t bytes) {
    const auto finish = [&](const char* code, jobject owner) {
        return construct(env,
                         "rgn/internal/jni/navigation/execution/NativeStop$Build",
                         "(Lrgn/support/Status;JLjava/util/Optional;)V",
                         status(env, code),
                         static_cast<jlong>(sizeof(StopPeer)),
                         optional(env, owner));
    };
    if (!value)
        return finish("ABSENT", nullptr);
    if (bytes < sizeof(StopPeer))
        return finish("MEMORY_LIMIT", nullptr);
    // Fixed-size sealed facts: O(1) copy/control, no model/world/authority retained.
    // VM/allocator metadata and host state identity lifetime are separate.
    return publishPeer(
        env, std::make_unique<StopPeer>(StopPeer{std::move(*value)}), [&](jlong address) {
            return finish(
                "READY",
                construct(
                    env, "rgn/internal/jni/navigation/execution/NativeStop", "(J)V", address));
        });
}
}
using namespace rgn_java::jni;
namespace execution = rgn_java::jni::navigation::execution;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_execution_NativeStop_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& peer = execution::peer(handle);
        const auto& value = peer.stop();
        const auto* continuation = std::get_if<rgn::NavigationPartialContinuation>(&peer.value);
        return construct(
            *env,
            "rgn/internal/jni/navigation/execution/NativeStop$Info",
            "(Lrgn/movement/Observation;Lrgn/support/Revision;JLjava/util/Optional;)V",
            movement::observation(*env, value.observation()),
            movement::revision(*env, value.executionRevision()),
            static_cast<jlong>(sizeof(execution::StopPeer)),
            optional(*env,
                     continuation ? movement::state(*env, continuation->originalGoal()) : nullptr));
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_execution_NativeStop_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &execution::peer(handle);
        return true;
    });
}
