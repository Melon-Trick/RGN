// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "call.h"
#include "query_context.h"
#include <cassert>
#include <stdexcept>

namespace rgn_java::jni {
namespace {
thread_local Call* activeCall{};
}
void raise(JNIEnv& env, const char* type, const char* message) noexcept {
    if (env.ExceptionCheck())
        return;
    const auto klass = env.FindClass(type);
    if (klass) {
        env.ThrowNew(klass, message);
        env.DeleteLocalRef(klass);
    }
}
LocalFrame::LocalFrame(JNIEnv& env, jint capacity) noexcept
    : env_(env), open_(env.PushLocalFrame(capacity) == JNI_OK) {}
LocalFrame::~LocalFrame() {
    pop();
}
jobject LocalFrame::pop(jobject result) noexcept {
    if (!open_)
        return result;
    open_ = false;
    return env_.PopLocalFrame(result);
}
Call::Call(JNIEnv& env) noexcept : env_(env) {
    assert(!activeCall);
    activeCall = this;
}
Call::~Call() {
    activeCall = nullptr;
}
Call* Call::current() noexcept {
    return activeCall;
}
void Call::capture(LocalFrame& frame) noexcept {
    if (!env_.ExceptionCheck()) {
        frame.pop();
        return;
    }
    const auto local = env_.ExceptionOccurred();
    env_.ExceptionClear();
    const auto error = static_cast<jthrowable>(frame.pop(local));
    // Only our allocation-refusal exception may be absorbed, and ONLY while the
    // actual native grant has latched a failure. Arbitrary host errors survive.
    if (QueryScope::current() && QueryScope::current()->failure() != ResourceFailure::none) {
        const auto type =
            env_.FindClass("rgn/internal/jni/support/NativeQueryContext$ResourceRefusal");
        if (env_.ExceptionCheck())
            env_.ExceptionClear(); // Preserve the first error.
        const bool refused = type && env_.IsInstanceOf(error, type);
        if (type)
            env_.DeleteLocalRef(type);
        if (refused) {
            env_.DeleteLocalRef(error);
            return;
        }
    }
    if (!cause_)
        cause_ = error;
    else
        env_.DeleteLocalRef(error);
}
void Call::rethrow() noexcept {
    if (cause_)
        env_.Throw(cause_);
}
void Call::resultOwnsCause(jthrowable expected) {
    if (env_.ExceptionCheck() || expected != cause_)
        throw std::logic_error("Java result did not capture the active native cause");
    if (cause_) {
        env_.DeleteLocalRef(cause_);
        cause_ = nullptr;
    }
}
}
