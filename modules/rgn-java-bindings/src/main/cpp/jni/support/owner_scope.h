// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "objects.h"
namespace rgn_java::jni {
// Adapt the existing Java enter/leave protocol, without another owner flag or
// persistent loan. Resolve both methods before enter, so lookup failure cannot
// leave the original owner engaged. Cleanup preserves any pending Java error.
class OwnerScope final {
public:
    OwnerScope(JNIEnv& env, jobject owner) : env_(env), owner_(owner) {
        type_ = checked(env_, env_.FindClass("rgn/internal/jni/support/NativeOwner"));
        const auto enter = checked(env_, env_.GetMethodID(type_, "enter", "()J"));
        leave_ = checked(env_, env_.GetMethodID(type_, "leave", "()V"));
        env_.CallNonvirtualLongMethod(owner_, type_, enter);
        pending(env_);
    }
    ~OwnerScope() {
        const auto earlier = env_.ExceptionOccurred();
        if (earlier)
            env_.ExceptionClear();
        env_.CallNonvirtualVoidMethod(owner_, type_, leave_);
        const bool cleanupFailed = env_.ExceptionCheck();
        if (earlier) {
            if (cleanupFailed)
                env_.ExceptionClear();
            env_.Throw(earlier);
            env_.DeleteLocalRef(earlier);
        }
        env_.DeleteLocalRef(type_);
    }
    OwnerScope(const OwnerScope&) = delete;
    OwnerScope& operator=(const OwnerScope&) = delete;

private:
    JNIEnv& env_;
    jobject owner_;
    jclass type_{};
    jmethodID leave_{};
};
}
