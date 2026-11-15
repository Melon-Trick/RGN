// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "objects.h"

namespace rgn_java::jni {
// Synchronous sequential borrow. Callers own size limits, element type
// checks and local frames for the element and its conversions.
class ListCursor {
public:
    ListCursor(JNIEnv& env, jobject list) : env_(env) {
        required(env_, list);
        const auto iterable = checked(env_, env_.FindClass("java/lang/Iterable"));
        const auto method =
            checked(env_, env_.GetMethodID(iterable, "iterator", "()Ljava/util/Iterator;"));
        cursor_ = env_.CallObjectMethod(list, method);
        pending(env_);
        env_.DeleteLocalRef(iterable);
        const auto iterator = checked(env_, env_.FindClass("java/util/Iterator"));
        requireInstance(env_, cursor_, iterator);
        next_ = checked(env_, env_.GetMethodID(iterator, "next", "()Ljava/lang/Object;"));
        more_ = checked(env_, env_.GetMethodID(iterator, "hasNext", "()Z"));
        env_.DeleteLocalRef(iterator);
    }
    ~ListCursor() {
        env_.DeleteLocalRef(cursor_);
    }
    ListCursor(const ListCursor&) = delete;
    ListCursor& operator=(const ListCursor&) = delete;

    bool hasNext() {
        const auto value = env_.CallBooleanMethod(cursor_, more_);
        pending(env_);
        return value;
    }
    jobject next() {
        const auto value = env_.CallObjectMethod(cursor_, next_);
        pending(env_);
        return value;
    }

private:
    JNIEnv& env_;
    jobject cursor_{};
    jmethodID next_{}, more_{};
};
}
