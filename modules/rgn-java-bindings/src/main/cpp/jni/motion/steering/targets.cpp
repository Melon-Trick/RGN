// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "fixed_values.h"
#include "values.h"
#include "../../geometry/values.h"
#include "../../navigation/values.h"
#include "../../../motion/steering/fixed_wire.h"
#include "rgn_internal_jni_motion_steering_BoundSteeringTargets.h"

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
using rgn_java::steering::TargetWireLayout;

rgn::SteeringTargetObservation
readTarget(JNIEnv& env, jobject value, FixedAdmission& admission, const TargetWireLayout& layout) {
    // At most one motion. Decoding uses O(1) work and stack space excluding
    // JVM allocations. The owned result backs the kernel view for the call.
    admission.visit(layout.target);
    Record input(env, value);
    const auto point = geometry::vector(env, input.object("position", "Lrgn/geometry/Vec3;"));
    if (const auto motion = input.object("motion", "Lrgn/motion/steering/Steering$TargetMotion;")) {
        admission.visit(layout.motion);
        return {point, readTargetMotion(env, motion)};
    }
    return {point, {}};
}

rgn::SteeringLocalPose readLocalPose(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {geometry::vector(env, input.object("offset", "Lrgn/geometry/Vec3;")),
            geometry::vector(env, input.object("forward", "Lrgn/geometry/Vec3;")),
            geometry::vector(env, input.object("upHint", "Lrgn/geometry/Vec3;"))};
}

jobject resultValue(JNIEnv& env, const rgn::SteeringPredictedMotion& value) {
    return construct(env,
                     "rgn/motion/steering/SteeringTargets$PredictedMotion",
                     "(Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;D)V",
                     geometry::vector(env, value.position),
                     geometry::vector(env, value.velocity),
                     value.anticipation);
}

jobject resultValue(JNIEnv& env, const rgn::SteeringInterception& value) {
    return construct(env,
                     "rgn/motion/steering/SteeringTargets$Interception",
                     "(Lrgn/geometry/Vec3;D)V",
                     geometry::vector(env, value.position),
                     value.duration);
}

jobject resultValue(JNIEnv& env, const rgn::SteeringTargetObservation& value) {
    return targetValue(env, value);
}

jobject resultValue(JNIEnv& env, const rgn::SteeringPoseTarget& value) {
    return construct(
        env,
        "rgn/motion/steering/SteeringTargets$Pose",
        "(Lrgn/motion/steering/Steering$Target;Lrgn/motion/steering/Steering$FacingObservation;)V",
        targetValue(env, value.translation),
        facingValue(env, value.attitude));
}

template <class Evaluate>
jobject resolveTarget(JNIEnv& env, jlong maximumWork, jlong maximumWire, Evaluate&& evaluate) {
    return invokeValue<jobject>(env, [&] {
        navigation::reserveLocals(env);
        const auto layout = rgn_java::steering::targetWireLayout();
        FixedAdmission admission(maximumWire);
        try {
            rgn::WorkBudget work(amount(maximumWork));
            const auto [kind, value] = evaluate(layout, admission, work);
            const auto preference =
                kind == Kind::ready && value ? resultValue(env, *value) : nullptr;
            // The target API has a distinct public status for a feasible input
            // with no interception, using the same native issue.
            const auto outcome = kind == Kind::noInterception ? FixedStatus{"NO_PATH", kind}
                                                              : fixedStatus(kind, preference);
            return fixedOutcome(env, outcome, preference, work.used(), admission.used());
        } catch (const FixedWireRefusal&) {
            return fixedOutcome(env, {"MEMORY_LIMIT", Kind::ready}, nullptr, 0, admission.used());
        }
    });
}
} // namespace
} // namespace rgn_java::jni::steering

using namespace rgn_java::jni;

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_BoundSteeringTargets_predictLead(JNIEnv* env,
                                                                       jclass,
                                                                       jobject target,
                                                                       jobject epoch,
                                                                       jobject lead,
                                                                       jobject settings,
                                                                       jlong work,
                                                                       jlong wire) {
    return steering::resolveTarget(
        *env, work, wire, [&](const auto& layout, auto& admission, auto& credits) {
            admission.visit(layout.leadReport);
            const auto observed = steering::readTarget(*env, target, admission, layout);
            admission.visit(layout.epoch);
            const auto expected = steering::readEpoch(*env, epoch);
            admission.visit(layout.lead);
            const auto forecast = steering::readLead(*env, lead);
            admission.visit(layout.prediction);
            const auto prediction = steering::readPredictionSettings(*env, settings);
            if (prediction.maximumTargetAcceleration)
                admission.visit(layout.scalar);
            return rgn::predictSteeringLead(
                observed.view(), expected, forecast, prediction, credits);
        });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_BoundSteeringTargets_intercept(JNIEnv* env,
                                                                     jclass,
                                                                     jobject observer,
                                                                     jobject target,
                                                                     jobject epoch,
                                                                     jdouble maximumSpeed,
                                                                     jdouble horizon,
                                                                     jlong work,
                                                                     jlong wire) {
    return steering::resolveTarget(
        *env, work, wire, [&](const auto& layout, auto& admission, auto& credits) {
            admission.visit(layout.interceptionReport);
            admission.visit(layout.vector);
            const auto origin = geometry::vector(*env, observer);
            const auto observed = steering::readTarget(*env, target, admission, layout);
            std::optional<rgn::SteeringEpoch> expected;
            if (epoch) {
                admission.visit(layout.epoch);
                expected = steering::readEpoch(*env, epoch);
            }
            return rgn::predictSteeringInterception(
                origin, observed.view(), expected, maximumSpeed, horizon, credits);
        });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_BoundSteeringTargets_offset(JNIEnv* env,
                                                                  jclass,
                                                                  jobject frame,
                                                                  jobject localOffset,
                                                                  jobject epoch,
                                                                  jlong work,
                                                                  jlong wire) {
    return steering::resolveTarget(
        *env, work, wire, [&](const auto& layout, auto& admission, auto& credits) {
            admission.visit(layout.offsetReport);
            admission.visit(layout.frame);
            const auto observed = steering::readFrame(*env, frame);
            admission.visit(layout.vector);
            const auto offset = geometry::vector(*env, localOffset);
            admission.visit(layout.epoch);
            const auto expected = steering::readEpoch(*env, epoch);
            return rgn::resolveSteeringOffset(observed, offset, expected, credits);
        });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_BoundSteeringTargets_pose(
    JNIEnv* env, jclass, jobject frame, jobject local, jobject epoch, jlong work, jlong wire) {
    return steering::resolveTarget(
        *env, work, wire, [&](const auto& layout, auto& admission, auto& credits) {
            admission.visit(layout.localPose);
            const auto pose = steering::readLocalPose(*env, local);
            admission.visit(layout.poseReport);
            admission.visit(layout.frame);
            const auto observed = steering::readFrame(*env, frame);
            admission.visit(layout.epoch);
            const auto expected = steering::readEpoch(*env, epoch);
            return rgn::resolveSteeringPose(observed, pose, expected, credits);
        });
}
