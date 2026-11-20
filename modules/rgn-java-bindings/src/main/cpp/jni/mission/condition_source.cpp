// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "condition_source.h"
#include "values.h"
#include "../support/query_context.h"

namespace rgn_java::jni::mission {
ConditionSource::ConditionSource(JNIEnv& env, jobject callback)
    : dispatch_(env, callback, "rgn/internal/jni/mission/NativeConditionCallbacks", 32),
      read_(dispatch_.method(
          env,
          "read",
          "(Lrgn/mission/MissionCondition$Source;JJ)Lrgn/mission/MissionCondition$Reading;")) {}

rgn::ConditionReading ConditionSource::read(rgn::PredicateId predicate, rgn::WorkContext& context) {
    using Status = rgn::DecisionStatus;
    QueryScope scope(context);
    constexpr rgn::ConditionReading failure{Status::callbackFailure, {}};
    const auto result = dispatch_.call(failure, [&](JNIEnv& env, jclass type, jobject callback) {
        const auto reply = env.CallStaticObjectMethod(
            type, read_, callback, std::bit_cast<jlong>(predicate.value), scope.token());
        pending(env);
        if (scope.failure() != ResourceFailure::none)
            return failure;
        return readReading(env, reply);
    });
    switch (scope.failure()) {
        case ResourceFailure::workLimit:
            return {Status::workLimit, {}};
        case ResourceFailure::memoryLimit:
            return {Status::memoryLimit, {}};
        case ResourceFailure::allocationFailure:
            return {Status::allocationFailure, {}};
        case ResourceFailure::none:
            return result;
    }
    return failure;
}
}
