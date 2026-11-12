// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../support/objects.h"
#include "rgn_internal_jni_geometry_NativeGeometry.h"
#include <rgn/world/ground.h>
#include <array>
#include <utility>
using namespace rgn_java::jni;
namespace geo = rgn_java::jni::geometry;
namespace {
rgn::Aabb box(JNIEnv& env, jobject value) {
    const auto result = geo::bounds(env, value);
    if (!result)
        geo::invalid(env);
    return *result;
}
rgn::GroundUpAxis up(JNIEnv& env, jobject value) {
    using Axis = rgn::GroundUpAxis;
    constexpr std::array values{std::pair{"POSITIVE_X", Axis::positiveX},
                                std::pair{"POSITIVE_Y", Axis::positiveY},
                                std::pair{"POSITIVE_Z", Axis::positiveZ},
                                std::pair{"NEGATIVE_X", Axis::negativeX},
                                std::pair{"NEGATIVE_Y", Axis::negativeY},
                                std::pair{"NEGATIVE_Z", Axis::negativeZ}};
    for (const auto& [name, axis] : values)
        if (enumMatches(env,
                        value,
                        "rgn/navigation/ground/GroundRequest$Up",
                        name,
                        "Lrgn/navigation/ground/GroundRequest$Up;"))
            return axis;
    geo::invalid(env);
}
}
// Fixed record sizes: O(1) native work/stack and local references; no retained
// native heap/cache. Kernel scalar math included; JNI metadata/VM allocation
// costs excluded. No C DTO/wire or Java calculation is involved.
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_finite(JNIEnv* env,
                                                                                jclass,
                                                                                jobject a) {
    return invokeValue<jboolean>(*env, [&] { return geo::vector(*env, a).finite(); });
}
JNIEXPORT jdouble JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_length(JNIEnv* env,
                                                                               jclass,
                                                                               jobject a) {
    return invokeValue<jdouble>(*env, [&] { return geo::vector(*env, a).length(); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_unitValue(JNIEnv* env,
                                                                                  jclass,
                                                                                  jobject a) {
    return invokeValue<jobject>(*env, [&] {
        const auto value = geo::vector(*env, a).unit();
        return value ? geo::vector(*env, *value) : nullptr;
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_sameCoordinates(
    JNIEnv* env, jclass, jobject a, jobject b) {
    return invokeValue<jboolean>(*env,
                                 [&] { return geo::vector(*env, a) == geo::vector(*env, b); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_add(JNIEnv* env,
                                                                            jclass,
                                                                            jobject a,
                                                                            jobject b) {
    return invokeValue<jobject>(
        *env, [&] { return geo::vector(*env, geo::vector(*env, a) + geo::vector(*env, b)); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_subtract(JNIEnv* env,
                                                                                 jclass,
                                                                                 jobject a,
                                                                                 jobject b) {
    return invokeValue<jobject>(
        *env, [&] { return geo::vector(*env, geo::vector(*env, a) - geo::vector(*env, b)); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_multiply(JNIEnv* env,
                                                                                 jclass,
                                                                                 jobject a,
                                                                                 jdouble scalar) {
    return invokeValue<jobject>(*env,
                                [&] { return geo::vector(*env, geo::vector(*env, a) * scalar); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_divide(JNIEnv* env,
                                                                               jclass,
                                                                               jobject a,
                                                                               jdouble scalar) {
    return invokeValue<jobject>(*env,
                                [&] { return geo::vector(*env, geo::vector(*env, a) / scalar); });
}
JNIEXPORT jdouble JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_dot(JNIEnv* env,
                                                                            jclass,
                                                                            jobject a,
                                                                            jobject b) {
    return invokeValue<jdouble>(
        *env, [&] { return rgn::dot(geo::vector(*env, a), geo::vector(*env, b)); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_cross(JNIEnv* env,
                                                                              jclass,
                                                                              jobject a,
                                                                              jobject b) {
    return invokeValue<jobject>(*env, [&] {
        return geo::vector(*env, rgn::cross(geo::vector(*env, a), geo::vector(*env, b)));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_cornersValue(
    JNIEnv* env, jclass, jobject minimum, jobject maximum) {
    return invokeValue<jobject>(*env, [&] {
        const auto value =
            rgn::Aabb::fromCorners(geo::vector(*env, minimum), geo::vector(*env, maximum));
        return value ? geo::bounds(*env, *value) : nullptr;
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_geometry_NativeGeometry_triangleValue(JNIEnv* env, jclass, jobject value) {
    return invokeValue<jobject>(*env, [&] {
        if (!value)
            geo::invalid(*env);
        Record input(*env, value);
        const auto result =
            rgn::Aabb::fromTriangle({geo::vector(*env, input.object("a", "Lrgn/geometry/Vec3;")),
                                     geo::vector(*env, input.object("b", "Lrgn/geometry/Vec3;")),
                                     geo::vector(*env, input.object("c", "Lrgn/geometry/Vec3;"))});
        return result ? geo::bounds(*env, *result) : nullptr;
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_center(JNIEnv* env,
                                                                               jclass,
                                                                               jobject a) {
    return invokeValue<jobject>(*env, [&] { return geo::vector(*env, box(*env, a).center()); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_classify(JNIEnv* env,
                                                                                 jclass,
                                                                                 jobject a,
                                                                                 jobject point) {
    return invokeValue<jobject>(*env, [&] {
        const auto relation = box(*env, a).classify(geo::vector(*env, point));
        const char* name{};
        switch (relation) {
            case rgn::PointRelation::inside:
                name = "INSIDE";
                break;
            case rgn::PointRelation::outside:
                name = "OUTSIDE";
                break;
            case rgn::PointRelation::invalid:
                name = "INVALID";
                break;
        }
        return enumValue(
            *env, "rgn/geometry/Bounds$PointRelation", name, "Lrgn/geometry/Bounds$PointRelation;");
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_overlaps(JNIEnv* env,
                                                                                  jclass,
                                                                                  jobject a,
                                                                                  jobject b) {
    return invokeValue<jboolean>(*env, [&] { return box(*env, a).overlaps(box(*env, b)); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_merged(JNIEnv* env,
                                                                               jclass,
                                                                               jobject a,
                                                                               jobject b) {
    return invokeValue<jobject>(
        *env, [&] { return geo::bounds(*env, box(*env, a).merged(box(*env, b))); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_frameValue(
    JNIEnv* env, jclass, jobject frame, jobject point, jboolean inverse) {
    return invokeValue<jobject>(*env, [&] {
        Record input(*env, frame);
        const rgn::GroundFrame value{
            geo::vector(*env, input.object("origin", "Lrgn/geometry/Vec3;")),
            up(*env, input.object("up", "Lrgn/navigation/ground/GroundRequest$Up;"))};
        const auto result = inverse ? value.toLocal(geo::vector(*env, point))
                                    : value.toWorld(geo::vector(*env, point));
        return result ? geo::vector(*env, *result) : nullptr;
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_geometry_NativeGeometry_valid(JNIEnv* env,
                                                                               jclass,
                                                                               jobject settings) {
    return invokeValue<jboolean>(*env, [&] {
        Record s(*env, settings);
        return rgn::GroundSettings{s.number("cellSize"),
                                   s.number("cellHeight"),
                                   s.number("bodyHeight"),
                                   s.number("bodyRadius"),
                                   s.number("climb"),
                                   s.decimal("slopeDegrees"),
                                   s.decimal("contourErrorCells"),
                                   s.integer("edgeLengthCells"),
                                   s.integer("minimumRegionCells"),
                                   s.integer("mergeRegionCells"),
                                   s.integer("verticesPerPolygon"),
                                   s.number("inputError")}
            .valid();
    });
}
