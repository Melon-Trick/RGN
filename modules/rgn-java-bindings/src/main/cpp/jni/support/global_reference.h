// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <cstddef>

namespace rgn_java::jni {
// Owns one JNI global reference, not its Java peer or a navigation authority.
// JavaVM outlives all references. Release obtains the CURRENT thread's JNIEnv;
// a detached native cleanup thread is attached temporarily, without callbacks.
class GlobalReference {
public:
    GlobalReference(JNIEnv&, jobject);
    ~GlobalReference();
    GlobalReference(GlobalReference&&) noexcept;
    GlobalReference(const GlobalReference&) = delete;
    GlobalReference& operator=(const GlobalReference&) = delete;
    GlobalReference& operator=(GlobalReference&&) = delete;
    jobject get() const noexcept {
        return value_;
    }
    static std::size_t liveCount() noexcept;

private:
    JavaVM* vm_{};
    jobject value_{};
};
}
