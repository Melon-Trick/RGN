// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "objects.h"

namespace rgn_java::jni {
// Synchronous List access, no capture/retained facade. Families check counts
// against their own quotas and map a negative producer size before allocation.
class Sequence {
public:
    explicit Sequence(JNIEnv& env)
        : env_(env), type_(checked(env, env.FindClass("java/util/List"))) {
        size_ = checked(env, env.GetMethodID(type_, "size", "()I"));
        get_ = checked(env, env.GetMethodID(type_, "get", "(I)Ljava/lang/Object;"));
    }
    ~Sequence() {
        env_.DeleteLocalRef(type_);
    }
    Sequence(const Sequence&) = delete;
    Sequence& operator=(const Sequence&) = delete;
    jint count(jobject value) {
        required(env_, value);
        const auto count = env_.CallIntMethod(value, size_);
        pending(env_);
        return count;
    }
    jobject at(jobject value, jint index) {
        const auto item = env_.CallObjectMethod(value, get_, index);
        pending(env_);
        required(env_, item);
        return item;
    }

private:
    JNIEnv& env_;
    jclass type_;
    jmethodID size_{}, get_{};
};
}
