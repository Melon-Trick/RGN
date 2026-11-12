// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "global_reference.h"
#include <atomic>
#include <exception>
#include <new>
#include <stdexcept>
#include <utility>

namespace rgn_java::jni {
namespace {
std::atomic<std::size_t> references{};
}
GlobalReference::GlobalReference(JNIEnv& env, jobject source) {
    if (!source)
        throw std::invalid_argument("Missing Java reference");
    if (env.GetJavaVM(&vm_) != JNI_OK)
        throw std::runtime_error("Unavailable Java VM");
    value_ = env.NewGlobalRef(source);
    if (!value_)
        throw std::bad_alloc();
    ++references;
}
GlobalReference::GlobalReference(GlobalReference&& other) noexcept
    : vm_(std::exchange(other.vm_, nullptr)), value_(std::exchange(other.value_, nullptr)) {}
GlobalReference::~GlobalReference() {
    if (!value_)
        return;
    void* pointer{};
    const auto status = vm_->GetEnv(&pointer, JNI_VERSION_1_8);
    bool attached{};
    if (status == JNI_EDETACHED) {
        // VM interaction/attachment costs are external; no registry or deferred
        // release queue grows. One reference has O(1) retained native state.
        if (vm_->AttachCurrentThreadAsDaemon(&pointer, nullptr) != JNI_OK)
            std::terminate(); // Broken VM-lifetime/attachment invariant, never a silent leak.
        attached = true;
    } else if (status != JNI_OK) {
        std::terminate();
    }
    static_cast<JNIEnv*>(pointer)->DeleteGlobalRef(value_);
    --references;
    if (attached && vm_->DetachCurrentThread() != JNI_OK)
        std::terminate();
}
std::size_t GlobalReference::liveCount() noexcept {
    return references.load();
}
}
