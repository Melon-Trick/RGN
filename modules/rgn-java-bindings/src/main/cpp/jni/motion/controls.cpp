// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../geometry/values.h"
#include "../support/objects.h"
#include "rgn_internal_jni_motion_NativePlanarControls.h"
#include "../movement/values.h"
#include "../support/optional_double.h"
#include <rgn/motion/planar_drive.h>
#include <array>
#include <bit>
using namespace rgn_java::jni;
namespace geo = rgn_java::jni::geometry;
namespace {
rgn::PlanarControlSettings settings(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {geo::vector(env, input.object("up", "Lrgn/geometry/Vec3;")),
            input.number("minimumPlanarFraction"),
            input.number("tieTolerance"),
            input.flag("diagonal")};
}
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_motion_NativePlanarControls_valid(JNIEnv* env,
                                                                                   jclass,
                                                                                   jobject value) {
    return invokeValue<jboolean>(*env, [&] { return settings(*env, value).valid(); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_NativePlanarControls_direction(
    JNIEnv* env, jclass, jobject frame, jint longitudinal, jint lateral) {
    return invokeValue<jobject>(*env, [&] {
        Record input(*env, frame);
        const rgn::PlanarControlFrame value{
            geo::vector(*env, input.object("forward", "Lrgn/geometry/Vec3;")),
            geo::vector(*env, input.object("right", "Lrgn/geometry/Vec3;"))};
        return geo::vector(*env, value.direction({longitudinal, lateral}));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_NativePlanarControls_select(
    JNIEnv* env, jclass, jobject desired, jobject forward, jobject configuration) {
    return invokeValue<jobject>(*env, [&] {
        const auto result = rgn::selectPlanarControls(
            geo::vector(*env, desired), geo::vector(*env, forward), settings(*env, configuration));
        const char* state = "INVALID";
        const char* detail{};
        switch (result.status) {
            case rgn::PlanarControlStatus::ready:
                state = "READY";
                detail = "READY";
                break;
            case rgn::PlanarControlStatus::neutral:
                state = "ABSENT";
                detail = "NEUTRAL";
                break;
            case rgn::PlanarControlStatus::invalidView:
                detail = "INVALID_VIEW";
                break;
            case rgn::PlanarControlStatus::invalidInput:
                detail = "INVALID_INPUT";
                break;
            case rgn::PlanarControlStatus::invalidSettings:
                detail = "INVALID_SETTINGS";
                break;
        }
        const auto frame = construct(*env,
                                     "rgn/motion/controls/PlanarControls$Frame",
                                     "(Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;)V",
                                     geo::vector(*env, result.frame.forward),
                                     geo::vector(*env, result.frame.right));
        return construct(
            *env,
            "rgn/motion/controls/PlanarControls$Selection",
            "(Lrgn/support/Status;Lrgn/motion/controls/PlanarControls$Detail;IILrgn/motion/controls/PlanarControls$Frame;)V",
            status(*env, state),
            enumValue(*env,
                      "rgn/motion/controls/PlanarControls$Detail",
                      detail,
                      "Lrgn/motion/controls/PlanarControls$Detail;"),
            static_cast<jint>(result.axes.longitudinal),
            static_cast<jint>(result.axes.lateral),
            frame);
    });
}

namespace {
rgn::PlanarDriveSettings driveSettings(JNIEnv& env, jobject value) {
    Record input(env, value);
    Record response(env, input.object("response", "Lrgn/motion/controls/PlanarDrive$Response;"));
    Record weights(env, input.object("weights", "Lrgn/motion/controls/PlanarDrive$Weights;"));
    const auto mode = input.object("actuation", "Lrgn/motion/controls/PlanarDrive$Actuation;");
    const auto isMode = [&](const char* name) {
        return enumMatches(env,
                           mode,
                           "rgn/motion/controls/PlanarDrive$Actuation",
                           name,
                           "Lrgn/motion/controls/PlanarDrive$Actuation;");
    };
    rgn::PlanarActuation actuation;
    if (isMode("DISCRETE"))
        actuation = rgn::PlanarActuation::discrete;
    else if (isMode("ANALOG"))
        actuation = rgn::PlanarActuation::analog;
    else
        throw std::invalid_argument("Unknown planar actuation");
    return {settings(env, input.object("layout", "Lrgn/motion/controls/PlanarControls$Settings;")),
            actuation,
            {response.number("speed"),
             response.number("acceleration"),
             response.number("turnRate"),
             response.number("turnAcceleration"),
             response.number("deadZone")},
            {weights.number("position"),
             weights.number("velocity"),
             weights.number("exit"),
             weights.number("effort"),
             weights.number("switchCost"),
             weights.number("reversalCost"),
             weights.number("maximumHoldTime")}};
}
rgn::PlanarControlGate driveGate(JNIEnv& env, jobject value) {
    constexpr std::array names{
        "ACTIVE", "PROTECTED_PHASE", "DISCONTINUITY", "MANUAL", "DANGER", "STALE"};
    for (std::size_t i = 0; i < names.size(); ++i)
        if (enumMatches(env,
                        value,
                        "rgn/motion/controls/PlanarDrive$Gate",
                        names[i],
                        "Lrgn/motion/controls/PlanarDrive$Gate;"))
            return static_cast<rgn::PlanarControlGate>(i);
    throw std::invalid_argument("Unknown planar control gate");
}
std::optional<rgn::AppliedPlanarControl> appliedControl(JNIEnv& env, jobject feedback) {
    const auto value = optionalValue(env, feedback);
    if (!value)
        return {};
    Record input(env, value);
    Record axes(env, input.object("axes", "Lrgn/motion/controls/PlanarDrive$Axes;"));
    return rgn::AppliedPlanarControl{
        {std::bit_cast<std::uint64_t>(input.wide("body"))},
        movement::readRevision(env, input.object("source", "Lrgn/support/Revision;")),
        movement::readRevision(env, input.object("owner", "Lrgn/support/Revision;")),
        std::bit_cast<std::uint64_t>(input.wide("version")),
        {axes.number("longitudinal"), axes.number("lateral")},
        input.number("heldSince")};
}
rgn::PlanarDriveInput driveInput(JNIEnv& env, jobject value) {
    Record input(env, value);
    Record target(env, input.object("target", "Lrgn/motion/controls/PlanarDrive$Target;"));
    const auto vector = [&](const char* name) {
        return geo::vector(env, target.object(name, "Lrgn/geometry/Vec3;"));
    };
    return {movement::readObservation(env, input.object("observed", "Lrgn/movement/Observation;")),
            geo::vector(env, input.object("viewForward", "Lrgn/geometry/Vec3;")),
            input.number("turnRate"),
            input.number("step"),
            {vector("position"),
             vector("velocity"),
             vector("facing"),
             vector("exitVelocity"),
             target.number("maximumPositionError"),
             target.number("minimumExitSpeed"),
             readOptionalDouble(env,
                                target.object("alignmentTolerance", "Ljava/util/OptionalDouble;"))},
            driveGate(env, input.object("gate", "Lrgn/motion/controls/PlanarDrive$Gate;")),
            appliedControl(env, input.object("applied", "Ljava/util/Optional;"))};
}
jobject driveCommand(JNIEnv& env, const rgn::PlanarDriveCommand& value) {
    auto axes = construct(env,
                          "rgn/motion/controls/PlanarDrive$Axes",
                          "(DD)V",
                          value.axes.longitudinal,
                          value.axes.lateral);
    return construct(
        env,
        "rgn/motion/controls/PlanarDrive$Command",
        "(Lrgn/motion/controls/PlanarDrive$Axes;DLrgn/geometry/Vec3;Lrgn/geometry/Vec3;Z)V",
        axes,
        value.turnRate,
        geo::vector(env, value.predictedPosition),
        geo::vector(env, value.predictedVelocity),
        static_cast<jboolean>(value.retained));
}
}

JNIEXPORT jboolean JNICALL
Java_rgn_internal_jni_motion_NativePlanarControls_validDrive(JNIEnv* env, jclass, jobject value) {
    return invokeValue<jboolean>(*env, [&] { return driveSettings(*env, value).valid(); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_NativePlanarControls_drive(JNIEnv* env,
                                                                                  jclass,
                                                                                  jobject options,
                                                                                  jobject input) {
    return invokeValue<jobject>(*env, [&] {
        if (env->EnsureLocalCapacity(96) < 0)
            throw JavaException{};
        constexpr std::array names{"READY",
                                   "INVALID_SETTINGS",
                                   "INVALID_INPUT",
                                   "INVALID_VIEW",
                                   "MANUAL",
                                   "DANGER",
                                   "STALE",
                                   "UNREACHABLE"};
        const auto result =
            rgn::selectPlanarDrive(driveSettings(*env, options), driveInput(*env, input));
        return construct(
            *env,
            "rgn/motion/controls/PlanarDrive$Result",
            "(Lrgn/motion/controls/PlanarDrive$Status;Ljava/util/Optional;)V",
            enumValue(*env,
                      "rgn/motion/controls/PlanarDrive$Status",
                      names.at(static_cast<std::size_t>(result.status)),
                      "Lrgn/motion/controls/PlanarDrive$Status;"),
            optional(*env, result.command ? driveCommand(*env, *result.command) : nullptr));
    });
}
