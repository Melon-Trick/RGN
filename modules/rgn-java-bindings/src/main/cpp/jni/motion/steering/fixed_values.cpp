// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "fixed_values.h"
#include "values.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../support/text.h"

namespace rgn_java::jni::steering {
using Kind = rgn::SteeringStatus;

FixedAdmission::FixedAdmission(jlong maximum) : maximum_(amount(maximum)) {}

// Each accepted record advances the prefix in O(1) work and space. The
// caller charges the fixed records in its legacy order before reading them.
void FixedAdmission::visit(std::size_t width) {
    if (width > maximum_ - used_)
        throw FixedWireRefusal{};
    used_ += width;
}

jlong FixedAdmission::used() const noexcept {
    return static_cast<jlong>(used_);
}

FixedStatus fixedStatus(Kind kind, jobject preference) {
    return {kind == Kind::ready && !preference ? "NATIVE_FAILURE" : statusName(kind),
            kind == Kind::allocationFailure || kind == Kind::callbackFailure ? Kind::ready : kind};
}

jobject fixedOutcome(JNIEnv& env,
                     FixedStatus value,
                     jobject preference,
                     std::uint64_t work,
                     jlong wire,
                     std::size_t conversionPeakBytes) {
    return construct(
        env,
        "rgn/motion/steering/SteeringTargets$Outcome",
        "(Lrgn/support/Status;Lrgn/motion/steering/Steering$Issue;Ljava/util/Optional;JJJ)V",
        status(env, value.code),
        fixedIssueValue(env, value.issue),
        optional(env, preference),
        std::bit_cast<jlong>(work),
        wire,
        static_cast<jlong>(conversionPeakBytes));
}

rgn::SteeringGuideEpoch readGuideEpoch(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {readEpoch(env, input.object("steering", "Lrgn/motion/steering/Steering$Epoch;")),
            movement::readRevision(env, input.object("guide", "Lrgn/support/Revision;"))};
}

jobject planeValue(JNIEnv& env, const rgn::SteeringPlaneRequest& value) {
    if (value.strategy != rgn::steeringAlgorithms::maintainPlane)
        return nullptr;
    const auto& plane = value.target;
    return construct(
        env,
        "rgn/motion/steering/Steering$PlaneCorrection",
        "(Ljava/lang/String;Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;DLrgn/motion/steering/Steering$Epoch;)V",
        textValue(env, value.strategy),
        geometry::vector(env, plane.origin),
        geometry::vector(env, plane.normal),
        plane.signedDistance,
        epochValue(env, plane.epoch));
}

jobject targetValue(JNIEnv& env, const rgn::SteeringTargetObservation& value) {
    jobject motion{};
    if (value.motion) {
        const auto& sample = *value.motion;
        motion = construct(
            env,
            "rgn/motion/steering/Steering$TargetMotion",
            "(Lrgn/geometry/Vec3;Lrgn/support/Revision;Lrgn/support/Revision;DDLrgn/motion/steering/Steering$TimeModel;)V",
            geometry::vector(env, sample.velocity),
            movement::revision(env, sample.frame),
            movement::revision(env, sample.observation),
            sample.sampledAt,
            sample.validUntil,
            enumValue(env,
                      "rgn/motion/steering/Steering$TimeModel",
                      sample.timeModel == rgn::SteeringTargetTimeModel::instantaneous
                          ? "INSTANTANEOUS"
                          : "LINEAR",
                      "Lrgn/motion/steering/Steering$TimeModel;"));
    }
    return construct(env,
                     "rgn/motion/steering/Steering$Target",
                     "(Lrgn/geometry/Vec3;Lrgn/motion/steering/Steering$TargetMotion;)V",
                     geometry::vector(env, value.position),
                     motion);
}
}
