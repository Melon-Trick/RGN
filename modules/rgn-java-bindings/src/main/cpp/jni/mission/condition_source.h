// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/callback_dispatch.h"
#include "../support/query_context.h"
#include "values.h"

namespace rgn_java::jni::mission {
inline std::optional<rgn::DecisionStatus> queryRefusal(const QueryScope& scope) noexcept {
    using Status = rgn::DecisionStatus;
    switch (scope.failure()) {
        case ResourceFailure::workLimit:
            return Status::workLimit;
        case ResourceFailure::memoryLimit:
            return Status::memoryLimit;
        case ResourceFailure::allocationFailure:
            return Status::allocationFailure;
        case ResourceFailure::none:
            return {};
    }
    return Status::callbackFailure;
}

template <class Read>
rgn::ConditionReading
readCondition(const CallbackDispatch& dispatch, QueryScope& scope, Read&& read) {
    using Status = rgn::DecisionStatus;
    constexpr rgn::ConditionReading failure{Status::callbackFailure, {}};
    const auto result = dispatch.call(failure, [&](JNIEnv& env, jclass type, jobject callback) {
        const auto reply = read(env, type, callback);
        pending(env);
        if (scope.failure() != ResourceFailure::none)
            return failure;
        return readReading(env, reply);
    });
    if (const auto refused = queryRefusal(scope))
        return {*refused, {}};
    return result;
}

class ConditionSource final : public rgn::ConditionSource {
public:
    ConditionSource(JNIEnv&, jobject);
    rgn::ConditionReading read(rgn::PredicateId, rgn::WorkContext&) override;

private:
    CallbackDispatch dispatch_;
    jmethodID read_;
};
}
