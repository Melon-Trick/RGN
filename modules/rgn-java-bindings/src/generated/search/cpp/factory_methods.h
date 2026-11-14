// Generated callback descriptors; do not edit.
#pragma once
#include "jni/support/callback_dispatch.h"
namespace rgn_java::jni::navigation::factory::values {
inline constexpr char callbackClass[] = "rgn/internal/jni/navigation/search/FactoryCallbacks";
struct MethodIds {
    MethodIds(JNIEnv& env, const CallbackDispatch& dispatch) {
        create = dispatch.method(
            env,
            "create",
            "(Lrgn/navigation/search/SearchAlgorithm;Lrgn/navigation/search/SearchAlgorithm$Input;JLrgn/internal/jni/navigation/search/FactoryLifecycle;)Lrgn/internal/jni/navigation/search/FactoryLifecycle$Lease;");
        initial = dispatch.method(
            env,
            "initial",
            "(Lrgn/internal/jni/navigation/search/FactoryLifecycle$Lease;)Lrgn/navigation/search/SearchAlgorithm$Snapshot;");
        advance = dispatch.method(
            env,
            "advance",
            "(Lrgn/internal/jni/navigation/search/FactoryLifecycle$Lease;JJ)Lrgn/navigation/search/SearchAlgorithm$Snapshot;");
        cancel = dispatch.method(
            env,
            "cancel",
            "(Lrgn/internal/jni/navigation/search/FactoryLifecycle$Lease;)Lrgn/support/Status;");
        copy = dispatch.method(
            env,
            "copy",
            "(Lrgn/internal/jni/navigation/search/FactoryLifecycle$Lease;JJ)Lrgn/support/Status;");
        consumer = dispatch.method(
            env,
            "consumer",
            "(Lrgn/internal/jni/navigation/search/FactoryContext$ConsumerTarget;Lrgn/navigation/search/SearchSpace$Transition;J)Z");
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
    jmethodID consumer{};
    jmethodID sink{};
};
inline jmethodID retirementMethod(JNIEnv& env, jobject value) {
    auto type = checked(env, env.GetObjectClass(value));
    auto result = checked(
        env,
        env.GetMethodID(
            type, "retire", "(Lrgn/internal/jni/navigation/search/FactoryLifecycle$Storage;)Z"));
    env.DeleteLocalRef(type);
    return result;
}
}
