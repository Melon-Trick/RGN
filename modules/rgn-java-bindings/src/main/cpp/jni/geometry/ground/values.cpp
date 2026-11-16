// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../../movement/values.h"
#include <array>

namespace rgn_java::jni::ground {
namespace {
constexpr std::array axes{
    "POSITIVE_X", "POSITIVE_Y", "POSITIVE_Z", "NEGATIVE_X", "NEGATIVE_Y", "NEGATIVE_Z"};
}
rgn::GroundUpAxis up(JNIEnv& env, jobject value) {
    for (std::size_t index = 0; index < axes.size(); ++index)
        if (enumMatches(env,
                        value,
                        "rgn/navigation/ground/GroundRequest$Up",
                        axes[index],
                        "Lrgn/navigation/ground/GroundRequest$Up;"))
            return static_cast<rgn::GroundUpAxis>(index);
    geometry::invalid(env);
}
jobject up(JNIEnv& env, rgn::GroundUpAxis value) {
    return enumValue(env,
                     "rgn/navigation/ground/GroundRequest$Up",
                     axes.at(static_cast<std::size_t>(value)),
                     "Lrgn/navigation/ground/GroundRequest$Up;");
}
rgn::GroundSettings settings(Record& value) {
    return {value.number("cellSize"),
            value.number("cellHeight"),
            value.number("bodyHeight"),
            value.number("bodyRadius"),
            value.number("climb"),
            value.decimal("slopeDegrees"),
            value.decimal("contourErrorCells"),
            value.integer("edgeLengthCells"),
            value.integer("minimumRegionCells"),
            value.integer("mergeRegionCells"),
            value.integer("verticesPerPolygon"),
            value.number("inputError")};
}
rgn::GroundSettings settings(JNIEnv& env, jobject input) {
    Record value(env, input);
    return settings(value);
}
jobject settings(JNIEnv& env, const rgn::GroundSettings& value) {
    return construct(env,
                     "rgn/geometry/ground/GroundMesh$Settings",
                     "(DDDDDDFFIIII)V",
                     value.cellSize,
                     value.cellHeight,
                     value.bodyHeight,
                     value.bodyRadius,
                     value.maximumClimb,
                     value.maximumInputError,
                     value.maximumSlopeDegrees,
                     value.maximumContourErrorCells,
                     value.maximumEdgeLengthCells,
                     value.minimumRegionAreaCells,
                     value.mergeRegionAreaCells,
                     value.maximumVerticesPerPolygon);
}
jobject metadata(JNIEnv& env, const rgn::GroundMesh& value) {
    const auto frame = value.frame();
    const auto frameValue =
        construct(env,
                  "rgn/geometry/ground/GroundFrame",
                  "(Lrgn/geometry/Vec3;Lrgn/navigation/ground/GroundRequest$Up;)V",
                  geometry::vector(env, frame.origin),
                  up(env, frame.up));
    return construct(
        env,
        "rgn/navigation/ground/GroundSampling$Mesh",
        "(Lrgn/support/Revision;Lrgn/geometry/ground/GroundFrame;Lrgn/geometry/ground/GroundMesh$Settings;JJJ)V",
        movement::revision(env, value.revision()),
        frameValue,
        settings(env, value.settings()),
        static_cast<jlong>(value.vertices().size()),
        static_cast<jlong>(value.polygons().size()),
        static_cast<jlong>(value.corners().size()));
}
const char* statusName(rgn::GroundBuildStatus value) {
    constexpr std::array codes{"READY",
                               "NO_PATH",
                               "INVALID",
                               "INVALID",
                               "INVALID",
                               "NUMERIC_RANGE",
                               "WORK_LIMIT",
                               "MEMORY_LIMIT",
                               "MEMORY_LIMIT",
                               "MEMORY_LIMIT",
                               "ALLOCATION_FAILURE",
                               "NATIVE_FAILURE",
                               "NATIVE_FAILURE",
                               "REENTRANT"};
    return codes.at(static_cast<std::size_t>(value));
}
const char* statusName(rgn::GroundImportStatus value) {
    constexpr std::array codes{"READY",
                               "NO_PATH",
                               "INVALID",
                               "INVALID",
                               "NUMERIC_RANGE",
                               "NUMERIC_RANGE",
                               "WORK_LIMIT",
                               "MEMORY_LIMIT",
                               "MEMORY_LIMIT",
                               "MEMORY_LIMIT",
                               "MEMORY_LIMIT",
                               "ALLOCATION_FAILURE",
                               "NATIVE_FAILURE"};
    return codes.at(static_cast<std::size_t>(value));
}
jobject raster(JNIEnv& env, const std::optional<RasterFacts>& facts) {
    if (!facts)
        return optional(env, nullptr);
    constexpr std::array names{"BUILT",
                               "EMPTY",
                               "INVALID_INPUT",
                               "INVALID_SETTINGS",
                               "PRECISION_LOSS",
                               "NUMERIC_RANGE",
                               "WORK_LIMIT",
                               "CELL_LIMIT",
                               "TEMPORARY_MEMORY_LIMIT",
                               "RETAINED_MEMORY_LIMIT",
                               "ALLOCATION_FAILURE",
                               "RESOURCE_FAILURE",
                               "BACKEND_FAILURE",
                               "REENTRANT"};
    const auto& value = facts->statistics;
    const auto stats = construct(env,
                                 "rgn/geometry/ground/GroundMesh$Statistics",
                                 "(JJJJJIIIIIZ)V",
                                 static_cast<jlong>(value.work),
                                 static_cast<jlong>(value.peakTemporaryBytes),
                                 static_cast<jlong>(value.retainedBytes),
                                 static_cast<jlong>(value.peakRetainedBytes),
                                 static_cast<jlong>(value.controlBytes),
                                 value.cellsX,
                                 value.cellsZ,
                                 value.heightVoxels,
                                 value.radiusVoxels,
                                 value.climbVoxels,
                                 static_cast<jboolean>(value.topologyReused));
    return optional(
        env,
        construct(
            env,
            "rgn/internal/jni/geometry/ground/NativeGroundMesh$Raster",
            "(Lrgn/geometry/ground/GroundMesh$Detail;Lrgn/geometry/ground/GroundMesh$Statistics;)V",
            enumValue(env,
                      "rgn/geometry/ground/GroundMesh$Detail",
                      names.at(static_cast<std::size_t>(facts->status)),
                      "Lrgn/geometry/ground/GroundMesh$Detail;"),
            stats));
}
jobject imported(JNIEnv& env, const std::optional<ImportFacts>& facts) {
    if (!facts)
        return optional(env, nullptr);
    constexpr std::array names{"IMPORTED",
                               "EMPTY",
                               "INVALID_INPUT",
                               "INVALID_SETTINGS",
                               "PRECISION_LOSS",
                               "NUMERIC_RANGE",
                               "WORK_LIMIT",
                               "VERTEX_LIMIT",
                               "POLYGON_LIMIT",
                               "CORNER_LIMIT",
                               "RETAINED_MEMORY_LIMIT",
                               "ALLOCATION_FAILURE",
                               "RESOURCE_FAILURE"};
    constexpr std::array issues{
        "NONE", "REVISION", "FRAME", "SETTINGS", "VERTEX", "POLYGON", "CORNER", "EDGE"};
    const auto& value = facts->statistics;
    const auto stats =
        construct(env,
                  "rgn/internal/jni/geometry/ground/NativeGroundMesh$ImportStatistics",
                  "(JJJJ)V",
                  static_cast<jlong>(value.work),
                  static_cast<jlong>(value.retainedBytes),
                  static_cast<jlong>(value.peakRetainedBytes),
                  static_cast<jlong>(value.controlBytes));
    return optional(
        env,
        construct(
            env,
            "rgn/internal/jni/geometry/ground/NativeGroundMesh$Imported",
            "(Lrgn/geometry/ground/GroundMesh$ImportDetail;Lrgn/geometry/ground/GroundMesh$ImportIssue;Ljava/util/OptionalLong;Lrgn/internal/jni/geometry/ground/NativeGroundMesh$ImportStatistics;)V",
            enumValue(env,
                      "rgn/geometry/ground/GroundMesh$ImportDetail",
                      names.at(static_cast<std::size_t>(facts->status)),
                      "Lrgn/geometry/ground/GroundMesh$ImportDetail;"),
            enumValue(env,
                      "rgn/geometry/ground/GroundMesh$ImportIssue",
                      issues.at(static_cast<std::size_t>(facts->issue)),
                      "Lrgn/geometry/ground/GroundMesh$ImportIssue;"),
            movement::optionalLong(env, facts->element),
            stats));
}
jobject polygon(JNIEnv& env, const rgn::GroundPolygon& value) {
    return construct(env,
                     "rgn/geometry/ground/GroundMesh$Polygon",
                     "(JJLrgn/geometry/Vec3;)V",
                     static_cast<jlong>(value.firstCorner),
                     static_cast<jlong>(value.cornerCount),
                     geometry::vector(env, value.center));
}
jobject corner(JNIEnv& env, const rgn::GroundCorner& value) {
    return construct(env,
                     "rgn/geometry/ground/GroundMesh$Corner",
                     "(JLjava/util/OptionalLong;)V",
                     static_cast<jlong>(value.vertex),
                     movement::optionalLong(env, value.neighbor));
}
}
