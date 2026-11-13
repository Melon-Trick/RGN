// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "text.h"
#include "objects.h"
#include <limits>

namespace rgn_java::jni {
std::pmr::vector<char> readText(JNIEnv& env,
                                jstring input,
                                std::size_t maximum,
                                rgn::WorkBudget* work,
                                std::pmr::memory_resource& memory) {
    const auto stringType = checked(env, env.FindClass("java/lang/String"));
    requireInstance(env, input, stringType);
    env.DeleteLocalRef(stringType);
    const auto units = env.GetStringLength(input);
    pending(env);
    if (static_cast<std::size_t>(units) > maximum)
        throw TextError(TextFailure::memoryLimit);
    if (work && !work->consume(static_cast<std::uint64_t>(units)))
        throw TextError(TextFailure::workLimit);
    const auto type = checked(env, env.FindClass("rgn/internal/jni/support/Utf8"));
    const auto length =
        checked(env, env.GetStaticMethodID(type, "length", "(Ljava/lang/String;)J"));
    const auto bytes = env.CallStaticLongMethod(type, length, input);
    pending(env);
    if (bytes < 0)
        throw TextError(TextFailure::invalid);
    if (static_cast<std::uint64_t>(bytes) > maximum || bytes > std::numeric_limits<jint>::max())
        throw TextError(TextFailure::memoryLimit);
    if (work && !work->consume(static_cast<std::uint64_t>(bytes)))
        throw TextError(TextFailure::workLimit);
    std::pmr::vector<char> output(&memory);
    output.resize(static_cast<std::size_t>(bytes));
    // U UTF-16 units/K UTF-8 bytes: O(U+K) work, O(K) exact native payload, O(1)
    // JNI refs/codec state. JDK encoding writes directly into this bounded PMR
    // buffer: no temporary byte[] or per-byte JNI. VM/allocator costs excluded.
    if (bytes) {
        const auto buffer = checked(env, env.NewDirectByteBuffer(output.data(), bytes));
        const auto write = checked(
            env,
            env.GetStaticMethodID(type, "write", "(Ljava/lang/String;Ljava/nio/ByteBuffer;)V"));
        env.CallStaticVoidMethod(type, write, input, buffer);
        pending(env);
        env.DeleteLocalRef(buffer);
    }
    env.DeleteLocalRef(type);
    return output;
}
jstring textValue(JNIEnv& env, std::string_view input) {
    if (input.size() > static_cast<std::size_t>(std::numeric_limits<jint>::max()))
        throw TextError(TextFailure::memoryLimit);
    if (input.empty())
        return checked(env, env.NewStringUTF(""));
    const auto type = checked(env, env.FindClass("rgn/internal/jni/support/Utf8"));
    const auto read = checked(
        env, env.GetStaticMethodID(type, "read", "(Ljava/nio/ByteBuffer;)Ljava/lang/String;"));
    const auto buffer = checked(
        env,
        env.NewDirectByteBuffer(const_cast<char*>(input.data()), static_cast<jlong>(input.size())));
    const auto result =
        static_cast<jstring>(checked(env, env.CallStaticObjectMethod(type, read, buffer)));
    pending(env);
    env.DeleteLocalRef(buffer);
    env.DeleteLocalRef(type);
    return result;
}
}
