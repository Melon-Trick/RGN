// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/motion/passing_side.h>

namespace rgn_java::jni::steering {
struct FixedWireRefusal {};

class FixedAdmission {
public:
    explicit FixedAdmission(jlong maximum);
    void visit(std::size_t width);
    jlong used() const noexcept;

private:
    const std::size_t maximum_;
    std::size_t used_{};
};

struct FixedStatus {
    const char* code;
    rgn::SteeringStatus issue;
};

FixedStatus fixedStatus(rgn::SteeringStatus, jobject preference);
jobject fixedOutcome(JNIEnv&,
                     FixedStatus,
                     jobject preference,
                     std::uint64_t work,
                     jlong wire,
                     std::size_t conversionPeakBytes = 0);
rgn::SteeringGuideEpoch readGuideEpoch(JNIEnv&, jobject);
rgn::SteeringTargetMotion readTargetMotion(JNIEnv&, jobject);
rgn::SteeringLeadPrediction readLead(JNIEnv&, jobject);
rgn::SteeringPredictionSettings readPredictionSettings(JNIEnv&, jobject);
jobject planeValue(JNIEnv&, const rgn::SteeringPlaneRequest&);
jobject targetValue(JNIEnv&, const rgn::SteeringTargetObservation&);
}
