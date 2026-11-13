// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "rotation_values.h"
#include "../support/objects.h"
#include "rgn_internal_jni_geometry_NativeRotation.h"
#include <rgn/world/rigid_rotation.h>
#include <array>
#include <utility>
using namespace rgn_java::jni;
namespace geo = rgn_java::jni::geometry;
namespace {
rgn::CardinalAxis axis(JNIEnv& env, jobject value) {
    using Axis = rgn::CardinalAxis;
    constexpr std::array values{std::pair{"POSITIVE_X", Axis::positiveX},
                                std::pair{"NEGATIVE_X", Axis::negativeX},
                                std::pair{"POSITIVE_Y", Axis::positiveY},
                                std::pair{"NEGATIVE_Y", Axis::negativeY},
                                std::pair{"POSITIVE_Z", Axis::positiveZ},
                                std::pair{"NEGATIVE_Z", Axis::negativeZ}};
    for (const auto& [name, result] : values)
        if (enumMatches(
                env, value, "rgn/geometry/Rotation$Axis", name, "Lrgn/geometry/Rotation$Axis;"))
            return result;
    geo::invalid(env);
}
}
namespace rgn_java::jni::geometry {
std::optional<rgn::RigidRotation> readRotation(JNIEnv& env, jobject value) {
    required(env, value);
    const auto type = checked(env, env.FindClass("rgn/geometry/Rotation$Cardinal"));
    const bool cardinal = env.IsInstanceOf(value, type);
    env.DeleteLocalRef(type);
    Record input(env, value);
    if (cardinal) {
        const auto x = axis(env, input.object("x", "Lrgn/geometry/Rotation$Axis;"));
        const auto y = axis(env, input.object("y", "Lrgn/geometry/Rotation$Axis;"));
        const auto z = axis(env, input.object("z", "Lrgn/geometry/Rotation$Axis;"));
        const auto result = rgn::CardinalRotation::fromAxes(x, y, z);
        return result ? std::optional{rgn::RigidRotation{*result}} : std::nullopt;
    }
    const auto quaternion = checked(env, env.FindClass("rgn/geometry/Rotation$Quaternion"));
    const bool known = env.IsInstanceOf(value, quaternion);
    env.DeleteLocalRef(quaternion);
    if (!known)
        return {};
    return rgn::RigidRotation::fromQuaternion(
        input.number("scalar"), geo::vector(env, input.object("vector", "Lrgn/geometry/Vec3;")));
}
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeRotation_inspect(JNIEnv* env,
                                                                                jclass,
                                                                                jobject value) {
    return invokeValue<jobject>(*env, [&] {
        const auto result = geo::readRotation(*env, value);
        return construct(*env,
                         "rgn/geometry/Rotation$Inspection",
                         "(Lrgn/support/Status;Z)V",
                         status(*env, result ? "READY" : "INVALID"),
                         static_cast<jboolean>(result && result->isCardinal()));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeRotation_apply(
    JNIEnv* env, jclass, jobject value, jobject point, jboolean inverse) {
    return invokeValue<jobject>(*env, [&] {
        const auto input = geo::vector(*env, point);
        const auto configured = geo::readRotation(*env, value);
        const char* detail = "INVALID";
        jobject output{};
        if (configured && input.finite()) {
            const auto result = inverse ? configured->unrotate(input) : configured->rotate(input);
            detail = result.finite() ? "READY" : "NUMERIC_RANGE";
            if (result.finite())
                output = geo::vector(*env, result);
        }
        return construct(*env,
                         "rgn/geometry/Rotation$Applied",
                         "(Lrgn/support/Status;Ljava/util/Optional;)V",
                         status(*env, detail),
                         optional(*env, output));
    });
}
