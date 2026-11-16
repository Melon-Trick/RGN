// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/motion/steering_field.h>

namespace rgn_java::jni::steering {
struct FieldObservation {
    rgn::MovementObservation body;
    rgn::SteeringGuideEpoch epoch;
    rgn::SteeringFieldObservation view() const& noexcept {
        return {body, epoch};
    }
    rgn::SteeringFieldObservation view() const&& = delete;
};
FieldObservation readFieldObservation(JNIEnv&, jobject);
jobject fieldOutcome(JNIEnv&, const rgn::SteeringFieldResult&, std::uint64_t work, jlong wire);
}
