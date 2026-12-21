// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "call.h"
#include <bit>
#include <cstdint>
#include <memory>
#include <stdexcept>

namespace rgn_java::jni {
class JavaException final : public std::exception {
public:
    const char* what() const noexcept override {
        return "Java value conversion failed";
    }
};
inline void pending(JNIEnv& env) {
    if (env.ExceptionCheck())
        throw JavaException{};
}
template <class T>
T checked(JNIEnv& env, T value) {
    pending(env);
    if (!value)
        throw std::bad_alloc();
    return value;
}
inline void required(JNIEnv& env, jobject value) {
    if (!value) {
        raise(env, "java/lang/NullPointerException", "Missing native value");
        throw JavaException{};
    }
}
// Erased collection elements need a runtime check before JNI operations whose
// receiver type is a VM precondition. O(1) metadata, no payload copy or root.
inline void requireInstance(JNIEnv& env, jobject value, jclass expected) {
    required(env, value);
    const bool matches = env.IsInstanceOf(value, expected);
    pending(env);
    if (!matches) {
        raise(env, "java/lang/ClassCastException", "Unexpected native input value type");
        throw JavaException{};
    }
}
// Synchronous source access under an owner Call. The local Java reference keeps
// the proxy reachable and Call excludes reentrant destroy; Java checks its Thread
// (including virtual threads), closed/busy state. Copy the actual native owner
// before returning; never retain this borrowed Peer reference or JNIEnv.
template <class Peer>
Peer& readPeer(JNIEnv& env, jobject value, const char* expectedType) {
    if (!Call::current())
        throw std::logic_error("Native peer capture requires an owner call");
    required(env, value);
    const auto expected = checked(env, env.FindClass(expectedType));
    const bool matches = env.IsInstanceOf(value, expected);
    env.DeleteLocalRef(expected);
    if (!matches) {
        raise(env, "java/lang/IllegalArgumentException", "Unexpected native owner type");
        throw JavaException{};
    }
    const auto owner = checked(env, env.FindClass("rgn/internal/jni/support/NativeOwner"));
    const auto method = checked(env, env.GetMethodID(owner, "peerValue", "()J"));
    const auto address = env.CallNonvirtualLongMethod(value, owner, method);
    pending(env);
    env.DeleteLocalRef(owner);
    return *reinterpret_cast<Peer*>(static_cast<std::uintptr_t>(address));
}
// Fixed-size record access. The class reference is local to this JNI frame,
// never a global ClassLoader root. Field names/signatures belong to the family.
class Record {
public:
    Record(JNIEnv& env, jobject value) : env_(env), value_(value) {
        required(env, value);
        type_ = checked(env, env.GetObjectClass(value));
    }
    ~Record() {
        env_.DeleteLocalRef(type_);
    }
    Record(const Record&) = delete;
    Record& operator=(const Record&) = delete;
    double number(const char* name) {
        auto value = env_.GetDoubleField(value_, field(name, "D"));
        pending(env_);
        return value;
    }
    float decimal(const char* name) {
        auto value = env_.GetFloatField(value_, field(name, "F"));
        pending(env_);
        return value;
    }
    int integer(const char* name) {
        auto value = env_.GetIntField(value_, field(name, "I"));
        pending(env_);
        return value;
    }
    jlong wide(const char* name) {
        auto value = env_.GetLongField(value_, field(name, "J"));
        pending(env_);
        return value;
    }
    bool flag(const char* name) {
        auto value = env_.GetBooleanField(value_, field(name, "Z"));
        pending(env_);
        return value;
    }
    jobject object(const char* name, const char* signature) {
        auto value = env_.GetObjectField(value_, field(name, signature));
        pending(env_);
        return value;
    }

    // Retain IDs only for a final record returned by a typed callback.
    // Its dispatch pins the Java bridge and its resolved record types.
    // Resolve against the actual instance, never a process-wide class name.
    jfieldID field(const char* name, const char* signature) {
        return checked(env_, env_.GetFieldID(type_, name, signature));
    }

private:
    JNIEnv& env_;
    jobject value_;
    jclass type_{};
};
template <class... Args>
jobject construct(JNIEnv& env, const char* name, const char* signature, Args... args) {
    const auto type = checked(env, env.FindClass(name));
    const auto constructor = checked(env, env.GetMethodID(type, "<init>", signature));
    const auto value = checked(env, env.NewObject(type, constructor, args...));
    env.DeleteLocalRef(type);
    return value;
}
// The Java constructor/result graph may fail after receiving the address.
// Ownership transfers only after successful complete publication, never before
// new JavaPeer(...). Peer constructors must not publish themselves or register
// cleanup before returning. O(1) native state; Java/VM allocation work excluded.
template <class Peer, class Publish>
jobject publishPeer(JNIEnv& env, std::unique_ptr<Peer> peer, Publish&& publish) {
    if (!peer)
        throw std::invalid_argument("Missing native peer");
    const auto address = std::bit_cast<jlong>(reinterpret_cast<std::uintptr_t>(peer.get()));
    const auto result = checked(env, std::forward<Publish>(publish)(address));
    peer.release();
    return result;
}
inline jobject
enumValue(JNIEnv& env, const char* typeName, const char* name, const char* signature) {
    const auto type = checked(env, env.FindClass(typeName));
    const auto field = checked(env, env.GetStaticFieldID(type, name, signature));
    const auto result = checked(env, env.GetStaticObjectField(type, field));
    env.DeleteLocalRef(type);
    return result;
}
inline bool enumMatches(
    JNIEnv& env, jobject value, const char* typeName, const char* name, const char* signature) {
    required(env, value);
    const auto constant = enumValue(env, typeName, name, signature);
    const auto same = env.IsSameObject(value, constant);
    env.DeleteLocalRef(constant);
    return same;
}
inline jobject status(JNIEnv& env, const char* name) {
    return enumValue(env, "rgn/support/Status", name, "Lrgn/support/Status;");
}
inline jobject optional(JNIEnv& env, jobject value) {
    const auto type = checked(env, env.FindClass("java/util/Optional"));
    const auto method =
        checked(env,
                env.GetStaticMethodID(type,
                                      value ? "of" : "empty",
                                      value ? "(Ljava/lang/Object;)Ljava/util/Optional;"
                                            : "()Ljava/util/Optional;"));
    const auto result = checked(env,
                                value ? env.CallStaticObjectMethod(type, method, value)
                                      : env.CallStaticObjectMethod(type, method));
    env.DeleteLocalRef(type);
    return result;
}
inline jobject optionalValue(JNIEnv& env, jobject value) {
    required(env, value);
    const auto type = checked(env, env.FindClass("java/util/Optional"));
    const auto present = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    const auto hasValue = env.CallBooleanMethod(value, present);
    pending(env);
    jobject result{};
    if (hasValue) {
        const auto getter = checked(env, env.GetMethodID(type, "get", "()Ljava/lang/Object;"));
        result = checked(env, env.CallObjectMethod(value, getter));
    }
    env.DeleteLocalRef(type);
    return result;
}
}
