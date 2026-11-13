// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "population.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include <array>
#include <bit>
#include <limits>

namespace rgn_java::jni::avoidance {
std::size_t amount(jlong value) {
    if (value < 0 || static_cast<std::uint64_t>(value) > SIZE_MAX)
        throw Refusal{Kind::numericRange};
    return static_cast<std::size_t>(value);
}
jobject detail(JNIEnv& env, Kind value) {
    constexpr std::array names{"READY",
                               "INVALID_INPUT",
                               "INVALID_SETTINGS",
                               "STALE",
                               "INCOMPATIBLE_FRAME",
                               "MISSING_COVERAGE",
                               "ACTOR_LIMIT",
                               "DUPLICATE_BODY",
                               "WORK_LIMIT",
                               "MEMORY_LIMIT",
                               "ALLOCATION_FAILURE",
                               "RESOURCE_FAILURE",
                               "OUTPUT_LIMIT",
                               "NUMERIC_RANGE"};
    static_assert(names.size() == static_cast<std::size_t>(Kind::numericRange) + 1);
    return enumValue(env,
                     "rgn/internal/jni/motion/avoidance/NativeNeighbors$Detail",
                     names.at(static_cast<std::size_t>(value)),
                     "Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Detail;");
}
jobject publicStatus(JNIEnv& env, Kind value) {
    constexpr std::array names{"READY",
                               "INVALID",
                               "INVALID",
                               "STALE",
                               "INVALID",
                               "MISSING_DATA",
                               "MEMORY_LIMIT",
                               "INVALID",
                               "WORK_LIMIT",
                               "MEMORY_LIMIT",
                               "ALLOCATION_FAILURE",
                               "NATIVE_FAILURE",
                               "MEMORY_LIMIT",
                               "NUMERIC_RANGE"};
    static_assert(names.size() == static_cast<std::size_t>(Kind::numericRange) + 1);
    return status(env, names.at(static_cast<std::size_t>(value)));
}
jobject statistics(JNIEnv& env, const rgn::NeighborBuildStatistics& s) {
    return construct(env,
                     "rgn/internal/jni/motion/avoidance/NativeNeighbors$Statistics",
                     "(JJJJJJJJJ)V",
                     static_cast<jlong>(s.work),
                     static_cast<jlong>(s.actors),
                     static_cast<jlong>(s.nodes),
                     static_cast<jlong>(s.observationBytes),
                     static_cast<jlong>(s.indexBytes),
                     static_cast<jlong>(s.retainedBytes),
                     static_cast<jlong>(s.peakRetainedBytes),
                     static_cast<jlong>(s.controlBytes),
                     static_cast<jlong>(s.quotaControlBytes));
}
rgn::NeighborDescription readDescription(JNIEnv& env, jobject value) {
    Record v(env, value);
    std::optional<rgn::Aabb> coverage;
    if (const auto box = optionalValue(env, v.object("coverage", "Ljava/util/Optional;"))) {
        coverage = geometry::bounds(env, box);
        if (!coverage)
            throw Refusal{Kind::invalidInput};
    }
    return {movement::readRevision(env, v.object("revision", "Lrgn/support/Revision;")),
            movement::readRevision(env, v.object("frame", "Lrgn/support/Revision;")),
            v.number("sampledAt"),
            v.number("validUntil"),
            coverage};
}
jobject description(JNIEnv& env, const rgn::NeighborDescription& v) {
    return construct(env,
                     "rgn/internal/jni/motion/avoidance/NativeNeighbors$Description",
                     "(Lrgn/support/Revision;Lrgn/support/Revision;DDLjava/util/Optional;)V",
                     movement::revision(env, v.revision),
                     movement::revision(env, v.frame),
                     v.sampledAt,
                     v.validUntil,
                     optional(env, v.coverage ? geometry::bounds(env, *v.coverage) : nullptr));
}
rgn::NeighborObservation readActor(JNIEnv& env, jobject value) {
    const auto type =
        checked(env, env.FindClass("rgn/internal/jni/motion/avoidance/NativeNeighbors$Actor"));
    requireInstance(env, value, type);
    env.DeleteLocalRef(type);
    Record v(env, value);
    const auto box = geometry::bounds(env, v.object("envelope", "Lrgn/geometry/Bounds;"));
    if (!box)
        throw Refusal{Kind::invalidInput};
    const auto knowledge =
        v.object("knowledge", "Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Knowledge;");
    rgn::NeighborKnowledge k;
    if (enumMatches(env,
                    knowledge,
                    "rgn/internal/jni/motion/avoidance/NativeNeighbors$Knowledge",
                    "POSITION_ONLY",
                    "Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Knowledge;"))
        k = rgn::NeighborKnowledge::positionOnly;
    else if (enumMatches(env,
                         knowledge,
                         "rgn/internal/jni/motion/avoidance/NativeNeighbors$Knowledge",
                         "LINEAR_VELOCITY",
                         "Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Knowledge;"))
        k = rgn::NeighborKnowledge::linearVelocity;
    else
        throw Refusal{Kind::invalidInput};
    const auto policy = optionalValue(env, v.object("reciprocalPolicy", "Ljava/util/Optional;"));
    return {movement::readObservation(env, v.object("observation", "Lrgn/movement/Observation;")),
            *box,
            k,
            policy ? std::optional{movement::readRevision(env, policy)} : std::nullopt};
}
jobject actor(JNIEnv& env, const rgn::NeighborObservation& v) {
    return construct(
        env,
        "rgn/internal/jni/motion/avoidance/NativeNeighbors$Actor",
        "(Lrgn/movement/Observation;Lrgn/geometry/Bounds;Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Knowledge;Ljava/util/Optional;)V",
        movement::observation(env, v.observation),
        geometry::bounds(env, v.envelope),
        enumValue(env,
                  "rgn/internal/jni/motion/avoidance/NativeNeighbors$Knowledge",
                  v.knowledge == rgn::NeighborKnowledge::linearVelocity ? "LINEAR_VELOCITY"
                                                                        : "POSITION_ONLY",
                  "Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Knowledge;"),
        optional(env, v.reciprocalPolicy ? movement::revision(env, *v.reciprocalPolicy) : nullptr));
}
rgn::AvoidancePopulationSettings readSettings(JNIEnv& env, jobject value) {
    Record v(env, value);
    return {v.number("horizon"),
            v.number("maximumActorSpeed"),
            v.number("maximumActorRadius"),
            v.number("clearance"),
            geometry::vector(env, v.object("sideAxis", "Lrgn/geometry/Vec3;")),
            v.number("perpendicularTolerance"),
            v.number("normalInset"),
            v.number("maximumViolation")};
}
jobject settings(JNIEnv& env, const rgn::AvoidancePopulationSettings& v) {
    return construct(env,
                     "rgn/internal/jni/motion/avoidance/NativePopulation$Settings",
                     "(DDDDLrgn/geometry/Vec3;DDD)V",
                     v.horizon,
                     v.maximumActorSpeed,
                     v.maximumActorRadius,
                     v.clearance,
                     geometry::vector(env, v.sideAxis),
                     v.perpendicularTolerance,
                     v.normalInset,
                     v.maximumViolation);
}
}
