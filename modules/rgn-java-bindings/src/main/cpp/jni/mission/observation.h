// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/callback_dispatch.h"
#include <rgn/mission/state_machine.h>

namespace rgn_java::jni::mission {
jmethodID observationMethod(JNIEnv&, const CallbackDispatch&);
rgn::ConditionReading readObservation(const CallbackDispatch&,
                                      jmethodID,
                                      rgn::PredicateId,
                                      const rgn::MissionObservationView&,
                                      rgn::WorkContext&);
class Observation final : public rgn::MissionObservation {
public:
    Observation(JNIEnv&, jobject);
    rgn::ConditionReading
    read(rgn::PredicateId, const rgn::MissionObservationView&, rgn::WorkContext&) override;

private:
    CallbackDispatch dispatch_;
    jmethodID read_;
};

jobject stateId(JNIEnv&, rgn::MissionStateId);
jlong indexOrAbsent(std::optional<std::size_t>) noexcept;
}
