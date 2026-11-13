// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "query_context.h"
#include "call.h"
#include "rgn_internal_jni_support_NativeQueryContext.h"
#include <bit>
#include <cstdint>
#include <limits>
#include <stdexcept>

using namespace rgn_java::jni;
JNIEXPORT jlong JNICALL Java_rgn_internal_jni_support_NativeQueryContext_remaining(JNIEnv* env,
                                                                                   jclass,
                                                                                   jlong token) {
    auto* scope = QueryScope::find(*env, token);
    return scope ? static_cast<jlong>(scope->context().work.limit() - scope->context().work.used())
                 : 0;
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_support_NativeQueryContext_consumeCredits(
    JNIEnv* env, jclass, jlong token, jlong credits) {
    auto* scope = QueryScope::find(*env, token);
    if (!scope)
        return JNI_FALSE;
    if (credits < 0) {
        raise(*env, "java/lang/IllegalArgumentException", "Negative native credits");
        return JNI_FALSE;
    }
    return scope->context().work.consume(static_cast<std::uint64_t>(credits));
}
JNIEXPORT jlong JNICALL Java_rgn_internal_jni_support_NativeQueryContext_allocateScratch(
    JNIEnv* env, jclass, jlong token, jlong bytes, jlong alignment) {
    auto* scope = QueryScope::find(*env, token);
    if (!scope)
        return 0;
    if (bytes <= 0 || alignment <= 0
        || static_cast<std::uint64_t>(bytes) > std::numeric_limits<std::size_t>::max()
        || static_cast<std::uint64_t>(alignment) > std::numeric_limits<std::size_t>::max()
        || !std::has_single_bit(static_cast<std::uint64_t>(alignment))) {
        raise(*env, "java/lang/IllegalArgumentException", "Invalid native scratch request");
        return 0;
    }
    try {
        const auto pointer = reinterpret_cast<std::uintptr_t>(
            scope->allocate(static_cast<std::size_t>(bytes), static_cast<std::size_t>(alignment)));
        static_assert(sizeof(pointer) <= sizeof(jlong));
        return std::bit_cast<jlong>(static_cast<std::uint64_t>(pointer));
    } catch (const std::exception& error) {
        raise(*env, "java/lang/IllegalStateException", error.what());
    } catch (...) {
        raise(*env, "java/lang/IllegalStateException", "Unexpected native allocator failure");
    }
    return 0;
}
