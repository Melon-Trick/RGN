// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "observation.h"
#include "condition_source.h"
#include "payload.h"
#include "scoped_input.h"
#include "rgn_internal_jni_mission_NativeMissionObservation.h"

namespace rgn_java::jni::mission {
jobject stateId(JNIEnv& env, rgn::MissionStateId id) {
    return construct(
        env, "rgn/mission/StateMachine$StateId", "(J)V", std::bit_cast<jlong>(id.value));
}

jlong indexOrAbsent(std::optional<std::size_t> value) noexcept {
    return value ? static_cast<jlong>(*value) : jlong{-1};
}

jmethodID observationMethod(JNIEnv& env, const CallbackDispatch& dispatch) {
    return dispatch.method(
        env,
        "read",
        "(Lrgn/mission/MissionInstance$Observation;JLrgn/mission/MissionInstance$Input;J)Lrgn/mission/MissionCondition$Reading;");
}

rgn::ConditionReading readObservation(const CallbackDispatch& dispatch,
                                      jmethodID method,
                                      rgn::PredicateId predicate,
                                      const rgn::MissionObservationView& view,
                                      rgn::WorkContext& context) {
    ScopedInput scope(view.instance, context);
    return readCondition(dispatch, scope.query, [&](JNIEnv& env, jclass type, jobject callback) {
        const auto input =
            construct(env,
                      "rgn/mission/MissionInstance$Input",
                      "(Lrgn/mission/StateMachine$StateId;Lrgn/mission/MissionEvent;JJJ)V",
                      stateId(env, view.instance.state()),
                      event(env, view.event),
                      static_cast<jlong>(view.time.count()),
                      indexOrAbsent(view.timer),
                      static_cast<jlong>(view.submachineDepth));
        return env.CallStaticObjectMethod(type,
                                          method,
                                          callback,
                                          std::bit_cast<jlong>(predicate.value),
                                          input,
                                          scope.query.token());
    });
}

Observation::Observation(JNIEnv& env, jobject callback)
    : dispatch_(env, callback, "rgn/internal/jni/mission/NativeMissionObservation", 48),
      read_(observationMethod(env, dispatch_)) {}

rgn::ConditionReading Observation::read(rgn::PredicateId predicate,
                                        const rgn::MissionObservationView& view,
                                        rgn::WorkContext& context) {
    return readObservation(dispatch_, read_, predicate, view, context);
}
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeMissionObservation_factValue(
    JNIEnv* env, jclass, jlong token, jlong id) {
    using namespace rgn_java::jni;
    return invokeValue<jobject>(*env, [&]() -> jobject {
        auto* scope = mission::ScopedInput<rgn::MissionInstance>::find(*env, token);
        if (!scope)
            return nullptr;
        return mission::factReading(
            *env,
            scope->value.fact({std::bit_cast<std::uint64_t>(id)}, scope->query.context().work));
    });
}
