// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/callback_dispatch.h"
#include <rgn/mission/condition.h>

namespace rgn_java::jni::mission {
class ConditionSource final : public rgn::ConditionSource {
public:
    ConditionSource(JNIEnv&, jobject);
    rgn::ConditionReading read(rgn::PredicateId, rgn::WorkContext&) override;

private:
    CallbackDispatch dispatch_;
    jmethodID read_;
};
}
