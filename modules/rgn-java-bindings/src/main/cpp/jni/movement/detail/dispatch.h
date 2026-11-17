// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../context.h"
#include "../../support/callback_dispatch.h"
#include <rgn/support/quota_resource.h>
#include <type_traits>

namespace rgn_java::jni::movement::detail {
using rgn::MovementStatus;

// The existing scope owns refusal precedence and borrowed storage. Admission costs
// O(1) work and temporary space per result, excluding the callback and its codec.
// Consume the result only while the scope allows it. CallbackDispatch keeps the real cause.
template <class Scope, class Result, class Invoke, class Read>
Result scopedCallback(
    const CallbackDispatch& dispatch, Scope& scope, Result failure, Invoke&& invoke, Read&& read) {
    auto result = dispatch.call(failure, [&](JNIEnv& env, jclass type, jobject callback) {
        const auto output = invoke(env, type, callback, scope.query().token());
        pending(env);
        if (scope.outcome(MovementStatus::ready) != MovementStatus::ready)
            return failure;
        required(env, output);
        return read(env, output);
    });
    const auto refusal = scope.outcome(MovementStatus::ready);
    if (refusal == MovementStatus::ready)
        return result;
    if constexpr (std::is_same_v<Result, MovementStatus>)
        return refusal;
    else {
        failure.status = refusal;
        return failure;
    }
}

// Two candidates and one result use 96 local slots. The common support owns
// dispatch/Thread/reference mechanics; this family owns ModelScope and statuses.
class Dispatch : public CallbackDispatch {
public:
    Dispatch(JNIEnv& env, jobject callback)
        : CallbackDispatch(env, callback, "rgn/internal/jni/movement/NativeMovementCallbacks", 96) {
    }
    template <class Result, class Invoke, class Read>
    Result scoped(rgn::WorkContext& context,
                  rgn::MovementWorld* world,
                  const rgn::MovementCandidate* candidate,
                  Result failure,
                  Invoke&& invoke,
                  Read&& read) const noexcept {
        try {
            ModelScope scope(context, world, candidate);
            return scopedCallback(*this, scope, failure, invoke, read);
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
