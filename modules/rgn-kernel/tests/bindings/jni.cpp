// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "probe.h"
#include <jni.h>
#include <cstdint>

namespace {
struct JavaValidation {
    JNIEnv* env;
    jobject receiver;
    jmethodID method;
};

int32_t validateFromJava(void* context, uint64_t body, double minimum, double maximum) {
    const auto& validation = *static_cast<JavaValidation*>(context);
    if (validation.env->ExceptionCheck())
        return -1;
    const auto result = validation.env->CallIntMethod(
        validation.receiver, validation.method, static_cast<jlong>(body), minimum, maximum);
    return validation.env->ExceptionCheck() ? -1 : result;
}

template <typename Record>
Record* records(JNIEnv* env, jobject buffer, jint count) {
    if (!buffer || env->GetDirectBufferCapacity(buffer) < jlong(count) * jlong(sizeof(Record)))
        return nullptr;
    auto* const address = env->GetDirectBufferAddress(buffer);
    if (reinterpret_cast<std::uintptr_t>(address) % alignof(Record) != 0)
        return nullptr;
    return static_cast<Record*>(address);
}
} // namespace

// NOLINTNEXTLINE(readability-identifier-naming): JNI's prescribed linkage name.
extern "C" JNIEXPORT jint JNICALL Java_rgn_probe_JniProbe_prepare(
    JNIEnv* env, jclass, jobject input, jobject output, jint count, jobject callback) {
    if (count < 0)
        return -1;
    auto* const requests = records<const RgnProbeInput>(env, input, count);
    auto* const results = records<RgnProbeOutput>(env, output, count);
    if (!requests || !results)
        return -1;
    if (!callback)
        return rgnProbePrepare(requests, results, static_cast<uint32_t>(count), nullptr, nullptr);
    const auto type = env->GetObjectClass(callback);
    if (!type)
        return -1;
    const auto method = env->GetMethodID(type, "invoke", "(JDD)I");
    env->DeleteLocalRef(type);
    if (!method)
        return -1;
    JavaValidation validation{env, callback, method};
    return rgnProbePrepare(
        requests, results, static_cast<uint32_t>(count), validateFromJava, &validation);
}
