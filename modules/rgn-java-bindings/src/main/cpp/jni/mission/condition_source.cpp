// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "condition_source.h"

namespace rgn_java::jni::mission {
ConditionSource::ConditionSource(JNIEnv& env, jobject callback)
    : dispatch_(env, callback, "rgn/internal/jni/mission/NativeConditionCallbacks", 32),
      read_(dispatch_.method(
          env,
          "read",
          "(Lrgn/mission/MissionCondition$Source;JJ)Lrgn/mission/MissionCondition$Reading;")) {}

rgn::ConditionReading ConditionSource::read(rgn::PredicateId predicate, rgn::WorkContext& context) {
    QueryScope scope(context);
    return readCondition(dispatch_, scope, [&](JNIEnv& env, jclass type, jobject callback) {
        return env.CallStaticObjectMethod(
            type, read_, callback, std::bit_cast<jlong>(predicate.value), scope.token());
    });
}
}
