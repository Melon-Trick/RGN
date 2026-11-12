// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../geometry/values.h"
#include "../support/objects.h"
#include "rgn_internal_jni_motion_NativePlanarControls.h"
#include <rgn/world/planar_controls.h>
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
