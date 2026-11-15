// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../avoidance/population.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../support/text.h"
#include "rgn_internal_jni_motion_steering_NativePopulationGuidance.h"
#include <rgn/motion/traffic_steering.h>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;

// O(1) conversion time/scratch for a fixed request, the projected velocity
// and optional plane. Kernel lookups and JVM object storage are separate.
constexpr auto fixedBytes = sizeof(rgn::SteeringFrameObservation) + sizeof(rgn::SideGuide)
                            + sizeof(rgn::MovementObservation) + sizeof(rgn::TrafficObservation)
                            + sizeof(std::uint64_t) + sizeof(Kind) + sizeof(rgn::TrafficStage)
                            + 2 * sizeof(bool) + sizeof(rgn::SteeringVelocityTarget)
                            + sizeof(rgn::SteeringEpoch) + sizeof(rgn::SteeringPlaneTarget)
                            + rgn::steeringAlgorithms::moveVelocity.size()
                            + rgn::steeringAlgorithms::maintainPlane.size();

rgn::SourceRevision revision(JNIEnv& env, Record& input, const char* field) {
    return movement::readRevision(env, input.object(field, "Lrgn/support/Revision;"));
}

const char* stageName(rgn::TrafficStage value) noexcept {
    switch (value) {
        case rgn::TrafficStage::shiftToPass:
            return "SHIFT_TO_PASS";
        case rgn::TrafficStage::pass:
            return "PASS";
        case rgn::TrafficStage::returnToLane:
            return "RETURN_TO_LANE";
        case rgn::TrafficStage::matchFlow:
            return "MATCH_FLOW";
        case rgn::TrafficStage::joinFlow:
            return "JOIN_FLOW";
    }
    return nullptr;
}

jobject planeValue(JNIEnv& env, const rgn::SteeringPlaneRequest& request) {
    const auto& target = request.target;
    return construct(
        env,
        "rgn/motion/steering/Steering$PlaneCorrection",
        "(Ljava/lang/String;Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;DLrgn/motion/steering/Steering$Epoch;)V",
        textValue(env, request.strategy),
        geometry::vector(env, target.origin),
        geometry::vector(env, target.normal),
        target.signedDistance,
        epochValue(env, target.epoch));
}

jobject preferenceValue(JNIEnv& env, const rgn::TrafficPreference& preference) {
    const auto* stage = stageName(preference.stage);
    const auto* velocity = std::get_if<rgn::SteeringVelocityTarget>(&preference.drive.target);
    if (!stage || !velocity || preference.drive.strategy != rgn::steeringAlgorithms::moveVelocity
        || (preference.normal
            && preference.normal->strategy != rgn::steeringAlgorithms::maintainPlane))
        return nullptr;
    const auto target = construct(env,
                                  "rgn/motion/steering/Steering$Velocity",
                                  "(Lrgn/geometry/Vec3;)V",
                                  geometry::vector(env, velocity->velocity));
    const auto drive = construct(
        env,
        "rgn/motion/steering/Steering$Drive",
        "(Ljava/lang/String;Lrgn/motion/steering/Steering$Epoch;Lrgn/motion/steering/Steering$DriveTarget;)V",
        textValue(env, preference.drive.strategy),
        epochValue(env, preference.drive.epoch),
        target);
    return construct(
        env,
        "rgn/motion/steering/modes/TrafficSteering$Preference",
        "(Lrgn/motion/steering/modes/TrafficSteering$Stage;Lrgn/motion/steering/Steering$Drive;Ljava/util/Optional;)V",
        enumValue(env,
                  "rgn/motion/steering/modes/TrafficSteering$Stage",
                  stage,
                  "Lrgn/motion/steering/modes/TrafficSteering$Stage;"),
        drive,
        optional(env, preference.normal ? planeValue(env, *preference.normal) : nullptr));
}

jobject evaluateTraffic(JNIEnv& env,
                        jobject owner,
                        jobject request,
                        jobject limits,
                        std::size_t maneuverBytes,
                        auto evaluate) {
    navigation::reserveLocals(env);
    const auto& population = avoidance::borrowPopulation(env, owner);
    Record bounded(env, limits);
    const auto outcome = [&](const char* name,
                             Kind kind,
                             jobject preference,
                             std::uint64_t work,
                             std::size_t bytes) {
        return construct(
            env,
            "rgn/motion/steering/modes/TrafficSteering$Outcome",
            "(Lrgn/support/Status;Lrgn/motion/steering/Steering$Issue;Ljava/util/Optional;JJ)V",
            status(env, name),
            fixedIssueValue(env, kind),
            optional(env, preference),
            static_cast<jlong>(work),
            static_cast<jlong>(bytes));
    };
    const auto bytes = fixedBytes + maneuverBytes;
    if (amount(bounded.wide("maximumWireBytes")) < bytes)
        return outcome(statusName(Kind::memoryLimit), Kind::memoryLimit, nullptr, 0, 0);
    Record input(env, request);
    Record guide(env, input.object("guide", "Lrgn/motion/steering/modes/SideSteering$Guide;"));
    Record expected(
        env, input.object("expected", "Lrgn/motion/steering/modes/SideSteering$GuideEpoch;"));
    const auto frame =
        readFrame(env, guide.object("frame", "Lrgn/motion/steering/Steering$Frame;"));
    const auto self =
        movement::readObservation(env, input.object("observed", "Lrgn/movement/Observation;"));
    const rgn::TrafficObservation observed{
        self,
        static_cast<std::size_t>(input.integer("selfIndex")),
        revision(env, input, "population"),
        {readEpoch(env, expected.object("steering", "Lrgn/motion/steering/Steering$Epoch;")),
         revision(env, expected, "guide")}};
    rgn::WorkBudget work(amount(bounded.wide("work")));
    const auto result = evaluate(
        population,
        rgn::SideGuide{frame, guide.number("minimumOffset"), guide.number("maximumOffset")},
        observed,
        work);
    jobject preference{};
    if (result.preference) {
        preference = preferenceValue(env, *result.preference);
        if (!preference)
            return outcome("NATIVE_FAILURE", Kind::ready, nullptr, work.used(), bytes);
    }
    return outcome(statusName(result.status), result.status, preference, work.used(), bytes);
}
}
}

using namespace rgn_java::jni;
using namespace rgn_java::jni::steering;

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativePopulationGuidance_overtake(
    JNIEnv* env, jclass, jobject owner, jobject request, jobject maneuver, jobject limits) {
    return invoke<jobject>(*env, [&] {
        constexpr auto bytes =
            sizeof(std::size_t) + sizeof(rgn::SteeringSide) + sizeof(rgn::OvertakeSettings);
        return evaluateTraffic(
            *env,
            owner,
            request,
            limits,
            bytes,
            [&](const rgn::AvoidancePopulation& population,
                const rgn::SideGuide& guide,
                const rgn::TrafficObservation& observed,
                rgn::WorkBudget& work) -> rgn::TrafficResult {
                Record input(*env, maneuver);
                constexpr auto sideType = "rgn/motion/steering/modes/SideSteering$Side";
                constexpr auto sideSignature = "Lrgn/motion/steering/modes/SideSteering$Side;";
                const auto side = input.object("side", sideSignature);
                const bool left = enumMatches(*env, side, sideType, "LEFT", sideSignature);
                if (!left && !enumMatches(*env, side, sideType, "RIGHT", sideSignature))
                    return {Kind::invalidInput, {}};
                return rgn::evaluateOvertake(
                    population,
                    guide,
                    observed,
                    static_cast<std::size_t>(input.integer("slower")),
                    left ? rgn::SteeringSide::left : rgn::SteeringSide::right,
                    {input.number("cruiseSpeed"),
                     input.number("minimumSpeedAdvantage"),
                     input.number("returnGap"),
                     {input.number("minimumOffset"), input.number("clearance")}},
                    work);
            });
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativePopulationGuidance_merge(
    JNIEnv* env, jclass, jobject owner, jobject request, jobject maneuver, jobject limits) {
    return invoke<jobject>(*env, [&] {
        constexpr auto bytes = sizeof(rgn::MergeOpening) + sizeof(rgn::MergeSettings);
        return evaluateTraffic(*env,
                               owner,
                               request,
                               limits,
                               bytes,
                               [&](const rgn::AvoidancePopulation& population,
                                   const rgn::SideGuide& guide,
                                   const rgn::TrafficObservation& observed,
                                   rgn::WorkBudget& work) {
                                   Record input(*env, maneuver);
                                   return rgn::evaluateMerge(
                                       population,
                                       guide,
                                       observed,
                                       {static_cast<std::size_t>(input.integer("front")),
                                        static_cast<std::size_t>(input.integer("rear"))},
                                       {input.number("minimumGap"),
                                        input.number("maximumSpeed"),
                                        input.number("speedTolerance"),
                                        input.number("horizon")},
                                       work);
                               });
    });
}
