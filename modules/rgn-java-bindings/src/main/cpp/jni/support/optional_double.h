// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "objects.h"
#include <optional>

namespace rgn_java::jni {
// Both directions use O(1) JNI calls and local references. Keep absence
// distinct from zero and leave numeric validation to the owning operation.
// The caller's JNI frame owns the result and any pending exception.
inline std::optional<double> readOptionalDouble(JNIEnv& env, jobject value) {
    required(env, value);
    const auto type = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto present = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    const auto hasValue = env.CallBooleanMethod(value, present);
    pending(env);
    std::optional<double> result;
    if (hasValue) {
        const auto method = checked(env, env.GetMethodID(type, "getAsDouble", "()D"));
        result = env.CallDoubleMethod(value, method);
        pending(env);
    }
    env.DeleteLocalRef(type);
    return result;
}

inline jobject optionalDouble(JNIEnv& env, std::optional<double> value) {
    const auto type = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto method = checked(env,
                                env.GetStaticMethodID(type,
                                                      value ? "of" : "empty",
                                                      value ? "(D)Ljava/util/OptionalDouble;"
                                                            : "()Ljava/util/OptionalDouble;"));
    const auto result = checked(env,
                                value ? env.CallStaticObjectMethod(type, method, *value)
                                      : env.CallStaticObjectMethod(type, method));
    env.DeleteLocalRef(type);
    return result;
}
}
