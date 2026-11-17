// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "population.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include <array>
#include <bit>
#include <limits>

namespace rgn_java::jni::avoidance {
namespace {
rgn::AvoidancePopulationSettings readSettings(JNIEnv& env, Record& separation, Record& projection) {
    return {separation.number("horizon"),
            separation.number("maximumActorSpeed"),
            separation.number("maximumActorRadius"),
            separation.number("clearance"),
            geometry::vector(env, projection.object("sideAxis", "Lrgn/geometry/Vec3;")),
            projection.number("perpendicularTolerance"),
            projection.number("normalInset"),
            projection.number("maximumViolation")};
}
}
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
                     "rgn/motion/avoidance/NeighborSnapshot$Detail",
                     names.at(static_cast<std::size_t>(value)),
                     "Lrgn/motion/avoidance/NeighborSnapshot$Detail;");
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
                     "rgn/motion/avoidance/NeighborSnapshot$Statistics",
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
                     "rgn/motion/avoidance/NeighborSnapshot$Description",
                     "(Lrgn/support/Revision;Lrgn/support/Revision;DDLjava/util/Optional;)V",
                     movement::revision(env, v.revision),
                     movement::revision(env, v.frame),
                     v.sampledAt,
                     v.validUntil,
                     optional(env, v.coverage ? geometry::bounds(env, *v.coverage) : nullptr));
}
jobject sourceInfo(JNIEnv& env, const SourceState& state) {
    return construct(
        env,
        "rgn/motion/avoidance/NeighborSnapshot$Info",
        "(Lrgn/motion/avoidance/NeighborSnapshot$Description;Ljava/util/Optional;Lrgn/motion/avoidance/NeighborSnapshot$Statistics;JJJ)V",
        description(env, state.source->description()),
        optional(env, state.world ? movement::revision(env, *state.world) : nullptr),
        statistics(env, state.source->statistics()),
        static_cast<jlong>(state.work.used()),
        static_cast<jlong>(state.memory.resident()),
        static_cast<jlong>(state.memory.peak()));
}
rgn::NeighborObservation readActor(JNIEnv& env, jobject value) {
    const auto type = checked(env, env.FindClass("rgn/motion/avoidance/NeighborSnapshot$Actor"));
    requireInstance(env, value, type);
    env.DeleteLocalRef(type);
    Record v(env, value);
    const auto box = geometry::bounds(env, v.object("envelope", "Lrgn/geometry/Bounds;"));
    if (!box)
        throw Refusal{Kind::invalidInput};
    const auto knowledge =
        v.object("knowledge", "Lrgn/motion/avoidance/NeighborSnapshot$Knowledge;");
    rgn::NeighborKnowledge k;
    if (enumMatches(env,
                    knowledge,
                    "rgn/motion/avoidance/NeighborSnapshot$Knowledge",
                    "POSITION_ONLY",
                    "Lrgn/motion/avoidance/NeighborSnapshot$Knowledge;"))
        k = rgn::NeighborKnowledge::positionOnly;
    else if (enumMatches(env,
                         knowledge,
                         "rgn/motion/avoidance/NeighborSnapshot$Knowledge",
                         "LINEAR_VELOCITY",
                         "Lrgn/motion/avoidance/NeighborSnapshot$Knowledge;"))
        k = rgn::NeighborKnowledge::linearVelocity;
    else
        throw Refusal{Kind::invalidInput};
    const auto policy = optionalValue(env, v.object("reciprocalPolicy", "Ljava/util/Optional;"));
    return {movement::readObservation(env, v.object("observation", "Lrgn/movement/Observation;")),
            *box,
            k,
            policy ? std::optional{movement::readRevision(env, policy)} : std::nullopt};
}
SnapshotDescription readSnapshotDescription(JNIEnv& env, jobject value) {
    Record v(env, value);
    const auto world = movement::readRevision(env, v.object("world", "Lrgn/support/Revision;"));
    const auto coverage = geometry::bounds(env, v.object("coverage", "Lrgn/geometry/Bounds;"));
    if (!world.identity || !world.revision || !coverage)
        throw Refusal{Kind::invalidInput};
    return {world,
            {movement::readRevision(env, v.object("population", "Lrgn/support/Revision;")),
             movement::readRevision(env, v.object("frame", "Lrgn/support/Revision;")),
             v.number("sampledAt"),
             v.number("validUntil"),
             coverage}};
}
rgn::NeighborObservation readSnapshotActor(JNIEnv& env, jobject value) {
    const auto type = checked(env, env.FindClass("rgn/motion/avoidance/AvoidanceSnapshot$Actor"));
    requireInstance(env, value, type);
    env.DeleteLocalRef(type);
    Record v(env, value);
    const auto box = geometry::bounds(env, v.object("envelope", "Lrgn/geometry/Bounds;"));
    if (!box)
        throw Refusal{Kind::invalidInput};
    return {movement::readObservation(env, v.object("observation", "Lrgn/movement/Observation;")),
            *box,
            v.flag("hasVelocity") ? rgn::NeighborKnowledge::linearVelocity
                                  : rgn::NeighborKnowledge::positionOnly,
            {}};
}
rgn::AvoidancePopulationSettings readSnapshotSettings(JNIEnv& env, jobject limits, jobject axes) {
    Record separation(env, limits);
    Record projection(env, axes);
    return readSettings(env, separation, projection);
}
jobject actor(JNIEnv& env, const rgn::NeighborObservation& v) {
    return construct(
        env,
        "rgn/motion/avoidance/NeighborSnapshot$Actor",
        "(Lrgn/movement/Observation;Lrgn/geometry/Bounds;Lrgn/motion/avoidance/NeighborSnapshot$Knowledge;Ljava/util/Optional;)V",
        movement::observation(env, v.observation),
        geometry::bounds(env, v.envelope),
        enumValue(env,
                  "rgn/motion/avoidance/NeighborSnapshot$Knowledge",
                  v.knowledge == rgn::NeighborKnowledge::linearVelocity ? "LINEAR_VELOCITY"
                                                                        : "POSITION_ONLY",
                  "Lrgn/motion/avoidance/NeighborSnapshot$Knowledge;"),
        optional(env, v.reciprocalPolicy ? movement::revision(env, *v.reciprocalPolicy) : nullptr));
}
jobject populationInfo(JNIEnv& env, const PopulationPeer& owner) {
    // O(1) metadata reads and fixed-size Java copies. Actor count, index
    // traversal, allocator/VM internals and host callbacks are outside this read.
    const auto& value = owner.value.settings();
    const auto separation = construct(env,
                                      "rgn/motion/avoidance/AvoidanceSnapshot$Separation",
                                      "(DDDD)V",
                                      value.horizon,
                                      value.maximumActorSpeed,
                                      value.maximumActorRadius,
                                      value.clearance);
    const auto projection = construct(env,
                                      "rgn/motion/avoidance/AvoidanceSnapshot$Projection",
                                      "(Lrgn/geometry/Vec3;DDD)V",
                                      geometry::vector(env, value.sideAxis),
                                      value.perpendicularTolerance,
                                      value.normalInset,
                                      value.maximumViolation);
    return construct(
        env,
        "rgn/motion/avoidance/AvoidanceSnapshot$Info",
        "(Lrgn/motion/avoidance/NeighborSnapshot$Info;Lrgn/motion/avoidance/AvoidanceSnapshot$Separation;Lrgn/motion/avoidance/AvoidanceSnapshot$Projection;)V",
        sourceInfo(env, *owner.state),
        separation,
        projection);
}
}
