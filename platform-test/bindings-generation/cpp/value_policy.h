// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "jni/support/objects.h"
#include <optional>

namespace rgn_probe {
using namespace rgn_java::jni;
template <class T>
struct ValueCodec;
template <class T>
T readValue(JNIEnv& env, jobject value) {
    return ValueCodec<T>::read(env, value);
}
template <class T>
jobject copyValue(JNIEnv& env, const T& value) {
    return ValueCodec<T>::copy(env, value);
}
template <>
struct ValueCodec<std::uint64_t> {
    static std::uint64_t read(JNIEnv& env, jobject value) {
        required(env, value);
        auto type = checked(env, env.FindClass("rgn/generated/probe/Unsigned64"));
        auto method =
            checked(env, env.GetStaticMethodID(type, "bits", "(Ljava/math/BigInteger;)J"));
        auto result = env.CallStaticLongMethod(type, method, value);
        pending(env);
        env.DeleteLocalRef(type);
        return std::bit_cast<std::uint64_t>(result);
    }
    static jobject copy(JNIEnv& env, const std::uint64_t& value) {
        auto type = checked(env, env.FindClass("rgn/generated/probe/Unsigned64"));
        auto method =
            checked(env, env.GetStaticMethodID(type, "value", "(J)Ljava/math/BigInteger;"));
        auto result =
            checked(env, env.CallStaticObjectMethod(type, method, std::bit_cast<jlong>(value)));
        env.DeleteLocalRef(type);
        return result;
    }
};
template <class T>
struct ValueCodec<std::optional<T>> {
    static std::optional<T> read(JNIEnv& env, jobject value) {
        auto element = optionalValue(env, value);
        return element ? std::optional<T>{readValue<T>(env, element)} : std::nullopt;
    }
    static jobject copy(JNIEnv& env, const std::optional<T>& value) {
        return optional(env, value ? copyValue<T>(env, *value) : nullptr);
    }
};
}
