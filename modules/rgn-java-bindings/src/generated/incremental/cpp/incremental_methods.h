// Generated callback descriptors; do not edit.
#pragma once
#include "jni/support/callback_dispatch.h"
namespace rgn_java::jni::navigation::incremental::values {
inline constexpr char callbackClass[] = "rgn/internal/jni/navigation/search/IncrementalCallbacks";
struct MethodIds {
    MethodIds(JNIEnv& env, const CallbackDispatch& dispatch) {
        create = dispatch.method(
            env,
            "create",
            "(Lrgn/navigation/search/IncrementalAlgorithm;Lrgn/navigation/search/IncrementalAlgorithm$Input;JLrgn/internal/jni/navigation/search/FactoryLifecycle;)Lrgn/internal/jni/navigation/search/IncrementalLifecycle$Lease;");
        initial = dispatch.method(
            env,
            "initial",
            "(Lrgn/internal/jni/navigation/search/IncrementalLifecycle$Lease;)Lrgn/navigation/search/IncrementalAlgorithm$Snapshot;");
        advance = dispatch.method(
            env,
            "advance",
            "(Lrgn/internal/jni/navigation/search/IncrementalLifecycle$Lease;JJ)Lrgn/navigation/search/IncrementalAlgorithm$Snapshot;");
        cancel = dispatch.method(
            env,
            "cancel",
            "(Lrgn/internal/jni/navigation/search/IncrementalLifecycle$Lease;)Lrgn/support/Status;");
        copy = dispatch.method(
            env,
            "copy",
            "(Lrgn/internal/jni/navigation/search/IncrementalLifecycle$Lease;JJ)Lrgn/support/Status;");
        mutate = dispatch.method(
            env,
            "mutate",
            "(Lrgn/internal/jni/navigation/search/IncrementalLifecycle$Lease;JLrgn/navigation/search/IncrementalAlgorithm$Change;)Lrgn/navigation/search/IncrementalAlgorithm$Mutation;");
        consumer = dispatch.method(
            env,
            "consumer",
            "(Lrgn/internal/jni/navigation/search/IncrementalContext$ConsumerTarget;Lrgn/navigation/search/RevisableSearchGraph$Arc;J)Z");
        sink = dispatch.method(
            env,
            "sink",
            "(Lrgn/navigation/search/SearchAlgorithm$PathSink;Lrgn/navigation/search/SearchQuery$Step;)Z");
    }
    jmethodID create{};
    jmethodID initial{};
    jmethodID advance{};
    jmethodID cancel{};
    jmethodID copy{};
    jmethodID mutate{};
    jmethodID consumer{};
    jmethodID sink{};
};
}
