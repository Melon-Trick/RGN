// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../support/objects.h"
namespace rgn_java::jni::geometry {
rgn::Vec3 VectorFields::read(JNIEnv& env, jobject value) {
    required(env, value);
    if (!x) {
        Record fields(env, value);
        *this = {fields.field("x", "D"), fields.field("y", "D"), fields.field("z", "D")};
    }
    const auto number = [&](jfieldID field) {
        const auto component = env.GetDoubleField(value, field);
        pending(env);
        return component;
    };
    return {number(x), number(y), number(z)};
}
rgn::Vec3 vector(JNIEnv& env, jobject value) {
    return VectorFields{}.read(env, value);
}
jobject vector(JNIEnv& env, rgn::Vec3 value) {
    return construct(env, "rgn/geometry/Vec3", "(DDD)V", value.x, value.y, value.z);
}
std::optional<rgn::Aabb> bounds(JNIEnv& env, jobject value) {
    if (!value)
        return {};
    Record input(env, value);
    return rgn::Aabb::fromCorners(vector(env, input.object("minimum", "Lrgn/geometry/Vec3;")),
                                  vector(env, input.object("maximum", "Lrgn/geometry/Vec3;")));
}
jobject bounds(JNIEnv& env, const rgn::Aabb& value) {
    const auto minimum = vector(env, value.minimum());
    const auto maximum = vector(env, value.maximum());
    return construct(
        env, "rgn/geometry/Bounds", "(Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;)V", minimum, maximum);
}
void invalid(JNIEnv& env) {
    const auto error = static_cast<jthrowable>(construct(
        env, "rgn/geometry/GeometryException", "(Lrgn/support/Status;)V", status(env, "INVALID")));
    env.Throw(error);
    throw JavaException{};
}
}
