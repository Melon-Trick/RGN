// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "global_reference.h"
#include "../../support/owner_call.h"
#include <jni.h>
#include <exception>
#include <new>
#include <utility>
#include <optional>

namespace rgn_java::jni {
void raise(JNIEnv&, const char* type, const char* message) noexcept;

// Local JNI references cannot outlive their frame. A result/exception is promoted
// explicitly before PopLocalFrame; capacity is supplied by the owning converter.
class LocalFrame {
public:
    LocalFrame(JNIEnv&, jint capacity) noexcept;
    ~LocalFrame();
    LocalFrame(const LocalFrame&) = delete;
    LocalFrame& operator=(const LocalFrame&) = delete;
    bool valid() const noexcept {
        return open_;
    }
    jobject pop(jobject result = nullptr) noexcept;

private:
    JNIEnv& env_;
    bool open_{};
};

// Synchronous JNI entry only. Does not retain JNIEnv across calls or threads.
class Call {
public:
    explicit Call(JNIEnv&) noexcept;
    ~Call();
    Call(const Call&) = delete;
    Call& operator=(const Call&) = delete;
    static Call* current() noexcept;
    JNIEnv& environment() const noexcept {
        return env_;
    }
    bool failed() const noexcept {
        return cause_.has_value() || referenceFailure_;
    }
    jthrowable cause() const noexcept {
        return cause_ ? static_cast<jthrowable>(cause_->get()) : nullptr;
    }
    // Only after checked construction of a Java result retaining THIS cause.
    // On construction failure keep the saved cause for the exception boundary.
    void resultOwnsCause(jthrowable);
    void capture(LocalFrame&) noexcept;
    void rethrow() noexcept;

private:
    support::OwnerCallGuard ownerCall_;
    JNIEnv& env_;
    std::optional<GlobalReference> cause_;
    bool referenceFailure_{};
};
namespace detail {
template <class Result, class Function>
Result exceptionBoundary(JNIEnv& env, Call* call, Function&& operation) noexcept {
    try {
        auto result = std::forward<Function>(operation)();
        if (call)
            call->rethrow();
        return result;
    } catch (const std::bad_alloc&) {
        if (call && call->failed())
            call->rethrow();
        else
            raise(env, "java/lang/OutOfMemoryError", "Native allocation failed");
    } catch (const std::exception& error) {
        if (call && call->failed())
            call->rethrow();
        else
            raise(env, "java/lang/IllegalStateException", error.what());
    } catch (...) {
        if (call && call->failed())
            call->rethrow();
        else
            raise(env, "java/lang/IllegalStateException", "Unknown native failure");
    }
    return {};
}
}
// Owner operations may not start another owner operation from a callback.
template <class Result, class Function>
Result invoke(JNIEnv& env, Function&& operation) noexcept {
    if (support::OwnerCallGuard::busy()) {
        raise(env, "java/lang/IllegalStateException", "Reentrant native owner operation");
        return {};
    }
    Call call(env);
    return detail::exceptionBoundary<Result>(env, &call, std::forward<Function>(operation));
}
// Pure values are callable from a host callback. No authority, grant or error
// owner is created; an existing Call's saved cause remains untouched.
template <class Result, class Function>
Result invokeValue(JNIEnv& env, Function&& operation) noexcept {
    return detail::exceptionBoundary<Result>(env, nullptr, std::forward<Function>(operation));
}
}
