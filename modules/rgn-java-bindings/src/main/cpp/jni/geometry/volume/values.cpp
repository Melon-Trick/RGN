// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../values.h"
#include "../../movement/values.h"
#include <array>
#include <limits>

namespace rgn_java::jni::volume {
std::size_t size(jlong value) {
    if (value < 0 || static_cast<std::uint64_t>(value) > std::numeric_limits<std::size_t>::max())
        throw std::invalid_argument("Invalid native volume quota");
    return static_cast<std::size_t>(value);
}
const char* statusName(Kind value) {
    switch (value) {
        case Kind::ready:
            return "READY";
        case Kind::outside:
        case Kind::invalidInput:
        case Kind::invalidSettings:
            return "INVALID";
        case Kind::numericRange:
            return "NUMERIC_RANGE";
        case Kind::workLimit:
            return "WORK_LIMIT";
        case Kind::cellLimit:
        case Kind::temporaryMemoryLimit:
        case Kind::retainedMemoryLimit:
            return "MEMORY_LIMIT";
        case Kind::allocationFailure:
            return "ALLOCATION_FAILURE";
        case Kind::callbackFailure:
            return "CALLBACK_FAILURE";
        case Kind::stale:
            return "STALE";
        case Kind::stopped:
            return "CANCELLED";
        case Kind::missingData:
            return "MISSING_DATA";
        case Kind::unsupported:
            return "UNSUPPORTED";
        case Kind::resourceFailure:
            return "NATIVE_FAILURE";
    }
    throw std::logic_error("Unknown native volume status");
}
namespace {
constexpr std::array details{"READY",
                             "OUTSIDE",
                             "INVALID_INPUT",
                             "INVALID_SETTINGS",
                             "NUMERIC_RANGE",
                             "WORK_LIMIT",
                             "CELL_LIMIT",
                             "TEMPORARY_MEMORY_LIMIT",
                             "RETAINED_MEMORY_LIMIT",
                             "ALLOCATION_FAILURE",
                             "RESOURCE_FAILURE",
                             "CALLBACK_FAILURE",
                             "STALE",
                             "STOPPED",
                             "MISSING_DATA",
                             "UNSUPPORTED"};
}
jobject detail(JNIEnv& env, Kind value) {
    return enumValue(env,
                     "rgn/geometry/volume/VolumeGeometry$Detail",
                     details.at(static_cast<std::size_t>(value)),
                     "Lrgn/geometry/volume/VolumeGeometry$Detail;");
}
Kind readDetail(JNIEnv& env, jobject value) {
    for (std::size_t i = 0; i < details.size(); ++i)
        if (enumMatches(env,
                        value,
                        "rgn/geometry/volume/VolumeGeometry$Detail",
                        details[i],
                        "Lrgn/geometry/volume/VolumeGeometry$Detail;"))
            return static_cast<Kind>(i);
    return Kind::invalidInput;
}

namespace {
constexpr std::array regions{"FREE", "BLOCKED", "MIXED", "UNKNOWN", "MIXED_UNKNOWN"};
}
jobject region(JNIEnv& env, rgn::VolumeRegion value) {
    return enumValue(env,
                     "rgn/navigation/volume/VolumeHost$Region",
                     regions.at(static_cast<std::size_t>(value)),
                     "Lrgn/navigation/volume/VolumeHost$Region;");
}
rgn::VolumeRegion readRegion(JNIEnv& env, jobject value) {
    for (std::size_t index = 0; index < regions.size(); ++index)
        if (enumMatches(env,
                        value,
                        "rgn/navigation/volume/VolumeHost$Region",
                        regions[index],
                        "Lrgn/navigation/volume/VolumeHost$Region;"))
            return static_cast<rgn::VolumeRegion>(index);
    throw std::invalid_argument("Unknown volume region");
}
Kind callbackStatus(JNIEnv& env, jobject value) {
    constexpr std::array mappings{std::pair{"READY", Kind::ready},
                                  std::pair{"WORK_LIMIT", Kind::workLimit},
                                  std::pair{"MEMORY_LIMIT", Kind::temporaryMemoryLimit},
                                  std::pair{"STALE", Kind::stale},
                                  std::pair{"MISSING_DATA", Kind::missingData},
                                  std::pair{"UNSUPPORTED", Kind::unsupported},
                                  std::pair{"CANCELLED", Kind::stopped},
                                  std::pair{"NUMERIC_RANGE", Kind::numericRange},
                                  std::pair{"ALLOCATION_FAILURE", Kind::allocationFailure}};
    for (const auto& [name, mapped] : mappings)
        if (enumMatches(env, value, "rgn/support/Status", name, "Lrgn/support/Status;"))
            return mapped;
    return Kind::callbackFailure;
}
jobject statistics(JNIEnv& env, const rgn::VolumeBuildStatistics& value) {
    return construct(env,
                     "rgn/geometry/volume/VolumeGeometry$Statistics",
                     "(JJJJJJJJJJJJJJI)V",
                     static_cast<jlong>(value.work),
                     static_cast<jlong>(value.classifications),
                     static_cast<jlong>(value.cells),
                     static_cast<jlong>(value.branches),
                     static_cast<jlong>(value.leaves),
                     static_cast<jlong>(value.freeLeaves),
                     static_cast<jlong>(value.blockedLeaves),
                     static_cast<jlong>(value.mixedLeaves),
                     static_cast<jlong>(value.unknownLeaves),
                     static_cast<jlong>(value.peakTemporaryBytes),
                     static_cast<jlong>(value.retainedBytes),
                     static_cast<jlong>(value.peakRetainedBytes),
                     static_cast<jlong>(value.controlBytes),
                     static_cast<jlong>(value.descriptorBytes),
                     static_cast<jint>(value.deepestLeaf));
}
jobject cell(JNIEnv& env, const rgn::VolumeCell& value, rgn::SourceRevision revision) {
    const auto reference = construct(env,
                                     "rgn/geometry/volume/VolumeGeometry$CellRef",
                                     "(Lrgn/support/Revision;J)V",
                                     movement::revision(env, revision),
                                     static_cast<jlong>(value.id.value));
    return construct(
        env,
        "rgn/geometry/volume/VolumeGeometry$Cell",
        "(Lrgn/geometry/volume/VolumeGeometry$CellRef;Lrgn/geometry/Bounds;Lrgn/navigation/volume/VolumeHost$Region;IZ)V",
        reference,
        geometry::bounds(env, value.bounds),
        region(env, value.region),
        static_cast<jint>(value.depth),
        static_cast<jboolean>(value.leaf));
}
jobject
info(JNIEnv& env, const rgn::Volume& value, bool external, std::size_t declaredExternalBytes) {
    return construct(
        env,
        "rgn/geometry/volume/VolumeGeometry$Info",
        "(Lrgn/support/Revision;Lrgn/geometry/Vec3;Lrgn/geometry/Bounds;IZLrgn/geometry/volume/VolumeGeometry$Statistics;Lrgn/geometry/volume/VolumeGeometry$StorageKind;J)V",
        movement::revision(env, value.revision()),
        geometry::vector(env, value.origin()),
        geometry::bounds(env, value.bounds()),
        static_cast<jint>(value.settings().maximumDepth),
        static_cast<jboolean>(value.fullyKnown()),
        statistics(env, value.statistics()),
        enumValue(env,
                  "rgn/geometry/volume/VolumeGeometry$StorageKind",
                  external ? "EXTERNAL" : "NATIVE",
                  "Lrgn/geometry/volume/VolumeGeometry$StorageKind;"),
        static_cast<jlong>(declaredExternalBytes));
}
}
