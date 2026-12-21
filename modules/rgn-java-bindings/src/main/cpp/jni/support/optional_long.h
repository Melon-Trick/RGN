// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "objects.h"
#include <optional>

namespace rgn_java::jni {
// Keep absence distinct from zero. The owner interprets the signed duration
// or the bit pattern of an opaque ID. O(1) calls and local references.
inline std::optional<jlong> readOptionalLong(JNIEnv& env, jobject value) {
    required(env, value);
    const auto type = checked(env, env.FindClass("java/util/OptionalLong"));
    const auto present = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    const auto hasValue = env.CallBooleanMethod(value, present);
    pending(env);
    std::optional<jlong> result;
    if (hasValue) {
        const auto getter = checked(env, env.GetMethodID(type, "getAsLong", "()J"));
        const auto number = env.CallLongMethod(value, getter);
        pending(env);
        result = number;
    }
    env.DeleteLocalRef(type);
    return result;
}
}
