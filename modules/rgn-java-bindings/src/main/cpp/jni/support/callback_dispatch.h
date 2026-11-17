// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "global_reference.h"
#include "objects.h"

namespace rgn_java::jni {
inline GlobalReference dispatchClass(JNIEnv& env, const char* name) {
    const auto type = checked(env, env.FindClass(name));
    GlobalReference result(env, type);
    env.DeleteLocalRef(type);
    return result;
}
inline GlobalReference currentJavaThread(JNIEnv& env, jobject type) {
    const auto method = checked(
        env,
        env.GetStaticMethodID(static_cast<jclass>(type), "currentThread", "()Ljava/lang/Thread;"));
    const auto thread = checked(env, env.CallStaticObjectMethod(static_cast<jclass>(type), method));
    GlobalReference result(env, thread);
    env.DeleteLocalRef(thread);
    return result;
}
// Synchronous typed callback bridge. O(1) retained references and native stack
// per dispatch; fixed local capacity supplied by its converter, not input size.
// No JNIEnv, input graph or root registry retained. Host/VM/allocator work and
// QueryScope allocation metadata are excluded and owned by their caller.
class CallbackDispatch {
public:
    CallbackDispatch(JNIEnv& env, jobject callback, const char* bridge, jint localCapacity)
        : type_(dispatchClass(env, bridge)), callback_(env, callback),
          thread_(currentJavaThread(env, type_.get())), localCapacity_(localCapacity) {
        ownerCheck_ = method(env, "requireOwner", "(Ljava/lang/Thread;)V");
    }
    jmethodID method(JNIEnv& env, const char* name, const char* signature) const {
        return checked(env,
                       env.GetStaticMethodID(static_cast<jclass>(type_.get()), name, signature));
    }
    // Borrowed while this dispatch is held. Returning it to Java uses JNI's
    // ordinary reference semantics without another retained global reference.
    jobject callback() const noexcept {
        return callback_.get();
    }
    template <class Result, class Operation>
    Result call(Result failure, Operation&& operation) const noexcept {
        auto* owner = Call::current();
        if (!owner || owner->failed())
            return failure;
        auto& env = owner->environment();
        LocalFrame frame(env, localCapacity_);
        if (!frame.valid()) {
            owner->capture(frame);
            return failure;
        }
        auto result = invokeValue<Result>(env, [&] {
            // Java Thread identity survives carrier changes between calls.
            // A native thread ID would reject a valid virtual-thread owner.
            env.CallStaticVoidMethod(static_cast<jclass>(type_.get()), ownerCheck_, thread_.get());
            pending(env);
            return operation(env, static_cast<jclass>(type_.get()), callback_.get());
        });
        owner->capture(frame);
        if (owner->failed())
            return failure;
        return result;
    }

private:
    GlobalReference type_, callback_, thread_;
    jint localCapacity_;
    jmethodID ownerCheck_{};
};
}
