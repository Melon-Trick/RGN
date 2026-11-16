// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "fixed_values.h"
#include "values.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../navigation/values.h"
#include "../../support/text.h"
#include "../../../motion/steering/fixed_wire.h"
#include "rgn_internal_jni_motion_steering_BoundSteeringGuide.h"
#include <rgn/motion/steering_section.h>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;

struct Guide {
    rgn::SteeringFrameObservation frame;
    double minimumOffset, maximumOffset;
    rgn::SideGuide view() const& noexcept {
        return {frame, minimumOffset, maximumOffset};
    }
    rgn::SideGuide view() const&& = delete;
};

Guide readGuide(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {readFrame(env, input.object("frame", "Lrgn/motion/steering/Steering$Frame;")),
            input.number("minimumOffset"),
            input.number("maximumOffset")};
}

std::optional<rgn::SteeringSide> readSide(JNIEnv& env, jobject value) {
    constexpr auto type = "rgn/motion/steering/modes/SideSteering$Side";
    constexpr auto signature = "Lrgn/motion/steering/modes/SideSteering$Side;";
    if (enumMatches(env, value, type, "LEFT", signature))
        return rgn::SteeringSide::left;
    if (enumMatches(env, value, type, "RIGHT", signature))
        return rgn::SteeringSide::right;
    return {};
}

std::optional<rgn::Aabb> readBounds(JNIEnv& env, jobject value) {
    required(env, value);
    return geometry::bounds(env, value);
}

jobject
sideOutcome(JNIEnv& env, FixedStatus statusValue, jobject normal, std::uint64_t work, jlong wire) {
    return construct(
        env,
        "rgn/motion/steering/modes/SideSteering$Outcome",
        "(Lrgn/support/Status;Lrgn/motion/steering/Steering$Issue;Ljava/util/Optional;JJ)V",
        status(env, statusValue.code),
        fixedIssueValue(env, statusValue.issue),
        optional(env, normal),
        std::bit_cast<jlong>(work),
        wire);
}

template <class Resolve>
jobject resolveSide(JNIEnv& env,
                    jobject guide,
                    jobject expected,
                    jobject side,
                    jlong maximumWork,
                    jlong maximumWire,
                    Resolve&& evaluate) {
    return invokeValue<jobject>(env, [&] {
        navigation::reserveLocals(env);
        const auto layout = rgn_java::steering::sideWireLayout();
        FixedAdmission admission(maximumWire);
        try {
            admission.visit(layout.guide);
            admission.visit(layout.report);
            const auto native = readGuide(env, guide);
            const auto epoch = readGuideEpoch(env, expected);
            const auto direction = readSide(env, side);
            rgn::WorkBudget work(amount(maximumWork));
            const auto result =
                direction
                    ? evaluate(native.view(), epoch, *direction, work, admission, layout.passing)
                    : rgn::SidePreferenceResult{Kind::invalidInput, {}};
            const auto normal = result.status == Kind::ready && result.normal
                                    ? planeValue(env, *result.normal)
                                    : nullptr;
            return sideOutcome(
                env, fixedStatus(result.status, normal), normal, work.used(), admission.used());
        } catch (const FixedWireRefusal&) {
            return sideOutcome(env, {"MEMORY_LIMIT", Kind::ready}, nullptr, 0, admission.used());
        }
    });
}

rgn::SidePreferenceResult pass(JNIEnv& env,
                               jobject value,
                               const rgn::SideGuide& guide,
                               rgn::SteeringGuideEpoch expected,
                               rgn::SteeringSide side,
                               rgn::WorkBudget& work) {
    Record input(env, value);
    const auto current =
        movement::readObservation(env, input.object("current", "Lrgn/movement/Observation;"));
    const auto sampled =
        movement::readObservation(env, input.object("sampled", "Lrgn/movement/Observation;"));
    const auto body = readBounds(env, input.object("bodyEnvelope", "Lrgn/geometry/Bounds;"));
    const auto obstacle =
        readBounds(env, input.object("obstacleEnvelope", "Lrgn/geometry/Bounds;"));
    const auto epoch =
        readEpoch(env, input.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"));
    if (!body || !obstacle)
        return {Kind::invalidInput, {}};
    return rgn::resolvePassingSide(guide,
                                   expected,
                                   side,
                                   current,
                                   {sampled, *body, *obstacle, epoch},
                                   {input.number("minimumOffset"), input.number("clearance")},
                                   work);
}

jobject sectionPreference(JNIEnv& env, const rgn::SteeringSectionPreference& value) {
    const auto linear = value.composition().linear;
    if (linear != rgn::steeringAlgorithms::arrive)
        return nullptr;
    const auto normal = value.normal ? planeValue(env, *value.normal) : nullptr;
    if (value.normal && !normal)
        return nullptr;
    return construct(
        env,
        "rgn/motion/steering/modes/SectionSteering$Preference",
        "(Lrgn/motion/steering/Steering$Target;Ljava/lang/String;Ljava/util/Optional;)V",
        targetValue(env, value.target),
        textValue(env, *linear),
        optional(env, normal));
}

template <class Read, class Resolve>
jobject resolveSection(JNIEnv& env,
                       jobject request,
                       jlong maximumWork,
                       jlong maximumWire,
                       std::size_t sectionBytes,
                       const rgn_java::steering::SectionWireLayout& layout,
                       Read&& read,
                       Resolve&& evaluate) {
    return invokeValue<jobject>(env, [&] {
        navigation::reserveLocals(env);
        FixedAdmission admission(maximumWire);
        try {
            admission.visit(sectionBytes);
            const auto section = read();
            admission.visit(layout.query);
            admission.visit(layout.report);
            Record input(env, request);
            const auto expected = readGuideEpoch(
                env,
                input.object("expected", "Lrgn/motion/steering/modes/SideSteering$GuideEpoch;"));
            const auto position =
                geometry::vector(env, input.object("position", "Lrgn/geometry/Vec3;"));
            rgn::WorkBudget work(amount(maximumWork));
            const auto result =
                evaluate(section, expected, position, input.number("lookAhead"), work);
            const auto preference = result.status == Kind::ready && result.preference
                                        ? sectionPreference(env, *result.preference)
                                        : nullptr;
            return fixedOutcome(env,
                                fixedStatus(result.status, preference),
                                preference,
                                work.used(),
                                admission.used());
        } catch (const FixedWireRefusal&) {
            return fixedOutcome(env, {"MEMORY_LIMIT", Kind::ready}, nullptr, 0, admission.used());
        }
    });
}

jobject lane(JNIEnv& env,
             jobject value,
             jobject request,
             jlong work,
             jlong wire,
             decltype(rgn::followSteeringLane)* evaluate) {
    struct Lane {
        Guide guide;
        double length;
    };
    const auto layout = rgn_java::steering::sectionWireLayout();
    return resolveSection(
        env,
        request,
        work,
        wire,
        layout.lane,
        layout,
        [&] {
            Record input(env, value);
            return Lane{
                readGuide(env,
                          input.object("guide", "Lrgn/motion/steering/modes/SideSteering$Guide;")),
                input.number("length")};
        },
        [&](const Lane& section, auto expected, auto position, double distance, auto& credits) {
            return evaluate(
                {section.guide.view(), section.length}, expected, position, distance, credits);
        });
}

jobject corridor(JNIEnv& env, jobject value, jobject request, jlong work, jlong wire) {
    struct Corridor {
        std::optional<rgn::Aabb> bounds;
        rgn::Vec3 target;
        rgn::SteeringEpoch epoch;
        rgn::SourceRevision revision;
    };
    const auto layout = rgn_java::steering::sectionWireLayout();
    return resolveSection(
        env,
        request,
        work,
        wire,
        layout.corridor,
        layout,
        [&] {
            Record input(env, value);
            return Corridor{
                readBounds(env, input.object("bounds", "Lrgn/geometry/Bounds;")),
                geometry::vector(env, input.object("target", "Lrgn/geometry/Vec3;")),
                readEpoch(env, input.object("epoch", "Lrgn/motion/steering/Steering$Epoch;")),
                movement::readRevision(env, input.object("revision", "Lrgn/support/Revision;"))};
        },
        [](const Corridor& section, auto expected, auto position, double distance, auto& credits) {
            if (!section.bounds)
                return rgn::SteeringSectionResult{Kind::invalidInput, {}};
            return rgn::followSteeringCorridor(
                {*section.bounds, section.target, section.epoch, section.revision},
                expected,
                position,
                distance,
                credits);
        });
}
} // namespace
} // namespace rgn_java::jni::steering

using namespace rgn_java::jni;

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_BoundSteeringGuide_keep(JNIEnv* env,
                                                              jclass,
                                                              jobject guide,
                                                              jobject expected,
                                                              jobject side,
                                                              jdouble offset,
                                                              jlong work,
                                                              jlong wire) {
    return steering::resolveSide(
        *env,
        guide,
        expected,
        side,
        work,
        wire,
        [&](const auto& native, auto epoch, auto direction, auto& credits, auto&, std::size_t) {
            return rgn::resolveKeepSide(native, epoch, direction, offset, credits);
        });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_BoundSteeringGuide_pass(JNIEnv* env,
                                                              jclass,
                                                              jobject guide,
                                                              jobject expected,
                                                              jobject side,
                                                              jobject request,
                                                              jlong work,
                                                              jlong wire) {
    return steering::resolveSide(*env,
                                 guide,
                                 expected,
                                 side,
                                 work,
                                 wire,
                                 [&](const auto& native,
                                     auto epoch,
                                     auto direction,
                                     auto& credits,
                                     auto& admission,
                                     std::size_t bytes) {
                                     admission.visit(bytes);
                                     return steering::pass(
                                         *env, request, native, epoch, direction, credits);
                                 });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_BoundSteeringGuide_followLane(
    JNIEnv* env, jclass, jobject section, jobject request, jlong work, jlong wire) {
    return steering::lane(*env, section, request, work, wire, rgn::followSteeringLane);
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_BoundSteeringGuide_centerLane(
    JNIEnv* env, jclass, jobject section, jobject request, jlong work, jlong wire) {
    return steering::lane(*env, section, request, work, wire, rgn::centerSteeringLane);
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_BoundSteeringGuide_followCorridor(
    JNIEnv* env, jclass, jobject section, jobject request, jlong work, jlong wire) {
    return steering::corridor(*env, section, request, work, wire);
}
