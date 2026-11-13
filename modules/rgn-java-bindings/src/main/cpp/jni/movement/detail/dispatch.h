// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../context.h"
#include "../../support/callback_dispatch.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::movement::detail {
using rgn::MovementStatus;
// Two candidates and one result use 96 local slots. The common support owns
// dispatch/Thread/reference mechanics; this family owns ModelScope and statuses.
class Dispatch : public CallbackDispatch {
public:
    Dispatch(JNIEnv& env, jobject callback)
        : CallbackDispatch(env, callback, "rgn/internal/jni/movement/NativeMovementCallbacks", 96) {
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
};
}
