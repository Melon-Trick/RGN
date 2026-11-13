// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "objects.h"
#include <algorithm>
#include <array>
#include <bit>
#include <limits>
#include <optional>
#include <stdexcept>

namespace rgn_java::jni::generated {
template <class T>
struct Codec;
template <class T>
T readValue(JNIEnv& env, jobject value) {
    return Codec<T>::read(env, value);
}
template <class T>
jobject copyValue(JNIEnv& env, const T& value) {
    return Codec<T>::copy(env, value);
}
template <class T>
T countValue(jlong value) {
    if (value < 0 || static_cast<std::uint64_t>(value) > std::numeric_limits<T>::max())
        throw std::invalid_argument("Invalid nonnegative count");
    return static_cast<T>(value);
}
template <class T>
jlong countValue(T value) {
    if (value > static_cast<T>(std::numeric_limits<jlong>::max()))
        throw std::overflow_error("Native count exceeds Java signed count range");
    return static_cast<jlong>(value);
}
template <class T>
struct Codec<std::optional<T>> {
    static jobject copy(JNIEnv& env, const std::optional<T>& value) {
        return optional(env, value ? copyValue<T>(env, *value) : nullptr);
    }
};
template <class Projection>
jlongArray copyLongArray(JNIEnv& env, std::size_t size, Projection bits) {
    if (size > static_cast<std::size_t>(std::numeric_limits<jsize>::max()))
        throw std::overflow_error("Array exceeds JVM index range");
    auto result = checked(env, env.NewLongArray(static_cast<jsize>(size)));
    // K values: O(K) projection/writes, O(1) stack; no retained native buffer.
    // The caller preflights its output cap and cumulative grant. JVM object,
    // allocator and callback costs are not included in this structural bound.
    std::array<jlong, 64> block;
    for (std::size_t begin = 0; begin < size;) {
        const auto count = std::min(block.size(), size - begin);
        for (std::size_t j = 0; j < count; ++j)
            block[j] = bits(begin + j);
        env.SetLongArrayRegion(
            result, static_cast<jsize>(begin), static_cast<jsize>(count), block.data());
        pending(env);
        begin += count;
    }
    return result;
}
}
