// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../context.h"
#include "../../support/global_reference.h"
#include "../../support/objects.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::movement::detail {
using rgn::MovementStatus;
inline GlobalReference dispatchClass(JNIEnv& env) {
    const auto type =
        checked(env, env.FindClass("rgn/internal/jni/movement/NativeMovementCallbacks"));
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
// Fixed two candidates and one result fit 96 local slots (including conversion
// intermediates). O(1) native stack/references per dispatch; no retained inputs,
// root map or JNIEnv. Host/VM/allocator work and B scratch blocks are excluded;
// QueryScope's O(B) metadata/cleanup is charged to the borrowed scratch resource.
class Dispatch {
public:
    Dispatch(JNIEnv& env, jobject callback)
        : type_(dispatchClass(env)), callback_(env, callback),
          thread_(currentJavaThread(env, type_.get())) {
        ownerCheck_ = method(env, "requireOwner", "(Ljava/lang/Thread;)V");
    }
    jmethodID method(JNIEnv& env, const char* name, const char* signature) const {
        return checked(env,
                       env.GetStaticMethodID(static_cast<jclass>(type_.get()), name, signature));
    }
    template <class Result, class Operation>
    Result call(Result failure, Operation&& operation) const noexcept {
        auto* owner = Call::current();
        if (!owner || owner->failed())
            return failure;
        auto& env = owner->environment();
        LocalFrame frame(env, 96);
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
    template <class Result, class Operation>
    Result scoped(rgn::WorkContext& context,
                  rgn::MovementWorld* world,
                  const rgn::MovementCandidate* candidate,
                  Result failure,
                  Operation&& operation) const noexcept {
        try {
            ModelScope scope(context, world, candidate);
            auto result = call(failure, [&](JNIEnv& env, jclass type, jobject callback) {
                return operation(env, type, callback, scope.query().token());
            });
            const auto status = scope.outcome(result.status);
            if (status != result.status) {
                failure.status = status;
                return failure;
            }
            return result;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure.status = MovementStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            failure.status = MovementStatus::allocationFailure;
        } catch (const std::overflow_error&) {
            failure.status = MovementStatus::numericRange;
        } catch (...) {
            failure.status = MovementStatus::callbackFailure;
        }
        return failure;
    }

private:
    GlobalReference type_, callback_, thread_;
    jmethodID ownerCheck_{};
};
}
