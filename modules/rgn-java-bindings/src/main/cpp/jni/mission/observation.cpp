// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "observation.h"
#include "condition_source.h"
#include "payload.h"
#include "rgn_internal_jni_mission_NativeMissionObservation.h"

namespace rgn_java::jni::mission {
namespace {
class ObservationScope {
public:
    ObservationScope(const rgn::MissionInstance& instance, rgn::WorkContext& context)
        : query(context), instance_(instance) {
        active = this;
    }
    ~ObservationScope() {
        active = nullptr;
    }
    static ObservationScope* find(JNIEnv& env, jlong token) {
        const auto* found = QueryScope::find(env, token);
        if (!found)
            return nullptr;
        if (!active || found != &active->query) {
            raise(env, "java/lang/IllegalStateException", "Mission observation has ended");
            return nullptr;
        }
        return active;
    }
    rgn::MissionFactReading fact(rgn::MissionFactId id) const noexcept {
        return instance_.fact(id, query.context().work);
    }
    QueryScope query;

private:
    const rgn::MissionInstance& instance_;
    static thread_local ObservationScope* active;
};
thread_local ObservationScope* ObservationScope::active{};
}

jobject stateId(JNIEnv& env, rgn::MissionStateId id) {
    return construct(
        env, "rgn/mission/StateMachine$StateId", "(J)V", std::bit_cast<jlong>(id.value));
}

jlong indexOrAbsent(std::optional<std::size_t> value) noexcept {
    return value ? static_cast<jlong>(*value) : jlong{-1};
}

Observation::Observation(JNIEnv& env, jobject callback)
    : dispatch_(env, callback, "rgn/internal/jni/mission/NativeMissionObservation", 48),
      read_(dispatch_.method(
          env,
          "read",
          "(Lrgn/mission/MissionInstance$Observation;JLrgn/mission/MissionInstance$Input;J)Lrgn/mission/MissionCondition$Reading;")) {
}

rgn::ConditionReading Observation::read(rgn::PredicateId predicate,
                                        const rgn::MissionObservationView& view,
                                        rgn::WorkContext& context) {
    ObservationScope scope(view.instance, context);
    return readCondition(dispatch_, scope.query, [&](JNIEnv& env, jclass type, jobject callback) {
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
                                          read_,
                                          callback,
                                          std::bit_cast<jlong>(predicate.value),
                                          input,
                                          scope.query.token());
    });
}
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeMissionObservation_factValue(
    JNIEnv* env, jclass, jlong token, jlong id) {
    using namespace rgn_java::jni;
    return invokeValue<jobject>(*env, [&]() -> jobject {
        auto* scope = mission::ObservationScope::find(*env, token);
        if (!scope)
            return nullptr;
        return mission::factReading(*env, scope->fact({std::bit_cast<std::uint64_t>(id)}));
    });
}
