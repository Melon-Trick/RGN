// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../avoidance/population.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../support/text.h"
#include "rgn_internal_jni_motion_steering_NativePopulationGuidance.h"
#include <rgn/motion/queue.h>
#include <rgn/motion/yield.h>
#include <algorithm>
#include <bit>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
using NeighborKind = rgn::NeighborStatus;

// The kernel's drive/composition variants stay in C++. Charge only the output
// fields actually projected, using the largest possible fixed preference.
constexpr auto queueResultBytes = sizeof(Kind) + sizeof(bool) + sizeof(rgn::MovementBody)
                                  + sizeof(rgn::Vec3) + sizeof(rgn::SteeringEpoch)
                                  + 2 * sizeof(double);
constexpr auto yieldResultBytes =
    sizeof(NeighborKind) + sizeof(rgn::YieldAction) + sizeof(std::size_t)
    + sizeof(rgn::SteeringEpoch) + sizeof(bool) + std::max(sizeof(rgn::Vec3), sizeof(double))
    + std::max(rgn::steeringAlgorithms::arrive.size(), rgn::steeringAlgorithms::stop.size());

const rgn::AvoidancePopulation& population(JNIEnv& env, jobject value) {
    return readPeer<avoidance::PopulationPeer>(
               env, value, "rgn/internal/jni/motion/avoidance/NativePopulation")
        .value;
}

rgn::SourceRevision revision(JNIEnv& env, Record& record, const char* field) {
    return movement::readRevision(env, record.object(field, "Lrgn/support/Revision;"));
}

rgn::MovementObservation observed(JNIEnv& env, Record& request) {
    return movement::readObservation(env, request.object("observed", "Lrgn/movement/Observation;"));
}

rgn::SteeringEpoch epoch(JNIEnv& env, Record& request) {
    return readEpoch(env, request.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"));
}

jobject queueOutcome(JNIEnv& env,
                     const char* statusName,
                     Kind detail,
                     jobject value,
                     std::uint64_t work,
                     std::size_t bytes) {
    const bool noIssue =
        detail == Kind::memoryLimit || detail == Kind::workLimit || detail == Kind::numericRange;
    return construct(
        env,
        "rgn/motion/steering/modes/QueueSteering$Outcome",
        "(Lrgn/support/Status;Lrgn/motion/steering/Steering$Issue;Ljava/util/Optional;JJ)V",
        status(env, statusName),
        issueValue(env, noIssue ? Kind::ready : detail),
        optional(env, value),
        static_cast<jlong>(work),
        static_cast<jlong>(bytes));
}

std::optional<rgn::YieldMode> yieldMode(JNIEnv& env, jobject value) {
    constexpr const char* modes = "rgn/motion/steering/modes/YieldSteering$Mode";
    constexpr const char* signature = "Lrgn/motion/steering/modes/YieldSteering$Mode;";
    if (enumMatches(env, value, modes, "APPROACH", signature))
        return rgn::YieldMode::approach;
    if (enumMatches(env, value, modes, "GIVE_WAY", signature))
        return rgn::YieldMode::giveWay;
    if (enumMatches(env, value, modes, "UNTIL_CLEAR", signature))
        return rgn::YieldMode::untilClear;
    return {};
}

const char* actionName(rgn::YieldAction value) {
    switch (value) {
        case rgn::YieldAction::approach:
            return "APPROACH";
        case rgn::YieldAction::giveWay:
            return "GIVE_WAY";
        case rgn::YieldAction::hold:
            return "HOLD";
        case rgn::YieldAction::resume:
            return "RESUME";
    }
    throw std::logic_error("Unknown native yield action");
}

jobject yieldGuidance(JNIEnv& env, const rgn::SteeringComposition& composition) {
    const bool arrive = composition.linear == rgn::steeringAlgorithms::arrive;
    if (!arrive
        && (composition.linear != rgn::steeringAlgorithms::stop || !composition.terminalSpeedLimit))
        throw std::logic_error("Unknown native yield guidance");
    return construct(
        env,
        "rgn/motion/steering/modes/YieldSteering$Guidance",
        "(Ljava/lang/String;Ljava/util/Optional;Ljava/util/OptionalDouble;)V",
        textValue(env, *composition.linear),
        optional(env, arrive ? geometry::vector(env, composition.target.position) : nullptr),
        numberValue(env, arrive ? std::nullopt : composition.terminalSpeedLimit));
}

jobject
yieldOutcome(JNIEnv& env, NeighborKind kind, jobject value, std::uint64_t work, std::size_t bytes) {
    return construct(env,
                     "rgn/motion/steering/modes/YieldSteering$Outcome",
                     "(Lrgn/support/Status;Ljava/util/Optional;JJ)V",
                     avoidance::publicStatus(env, kind),
                     optional(env, value),
                     static_cast<jlong>(work),
                     static_cast<jlong>(bytes));
}
}
}

using namespace rgn_java::jni;
using namespace rgn_java::jni::steering;

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativePopulationGuidance_queue(
    JNIEnv* env, jclass, jobject owner, jobject link, jobject request, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto& source = *population(*env, owner).source();
        Record bounded(*env, limits);
        // Fixed decoded request and result, O(1) conversion time and scratch
        // independent of the order size. The kernel owns its traversal and work.
        constexpr auto bytes = sizeof(rgn::QueueLink) + sizeof(rgn::QueueObservation)
                               + sizeof(rgn::MovementObservation) + sizeof(rgn::QueueSettings)
                               + queueResultBytes + sizeof(std::uint64_t);
        if (amount(bounded.wide("maximumWireBytes")) < bytes)
            return queueOutcome(
                *env, statusName(Kind::memoryLimit), Kind::memoryLimit, nullptr, 0, 0);
        Record input(*env, request);
        Record order(*env, link);
        Record settings(
            *env, input.object("settings", "Lrgn/motion/steering/modes/QueueSteering$Settings;"));
        const auto self = observed(*env, input);
        rgn::WorkBudget work(amount(bounded.wide("work")));
        const auto result = rgn::evaluateQueueLink(
            source,
            {revision(*env, order, "order"),
             revision(*env, order, "population"),
             static_cast<std::size_t>(order.integer("count")),
             static_cast<std::size_t>(order.integer("selfIndex")),
             static_cast<std::size_t>(order.integer("predecessorIndex"))},
            {self,
             static_cast<std::size_t>(input.integer("rank")),
             revision(*env, input, "expectedOrder"),
             epoch(*env, input),
             geometry::vector(*env, input.object("forward", "Lrgn/geometry/Vec3;"))},
            {settings.number("minimumGap"),
             settings.number("timeHeadway"),
             settings.number("responseTime"),
             settings.number("maximumSpeed"),
             settings.number("brakingDeceleration")},
            work);
        jobject value{};
        if (result.preference) {
            const auto& preference = *result.preference;
            const auto* velocity =
                std::get_if<rgn::SteeringVelocityTarget>(&preference.drive.target);
            if (!velocity)
                return queueOutcome(
                    *env, "NATIVE_FAILURE", Kind::ready, nullptr, work.used(), bytes);
            value = construct(*env,
                              "rgn/motion/steering/modes/QueueSteering$Preference",
                              "(JDLrgn/geometry/Vec3;DLrgn/motion/steering/Steering$Epoch;)V",
                              std::bit_cast<jlong>(preference.predecessor.value),
                              preference.gap,
                              geometry::vector(*env, velocity->velocity),
                              preference.terminalSpeedLimit,
                              epochValue(*env, preference.drive.epoch));
        }
        return queueOutcome(
            *env, statusName(result.status), result.status, value, work.used(), bytes);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativePopulationGuidance_yield(
    JNIEnv* env, jclass, jobject owner, jobject directive, jobject request, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto& snapshot = population(*env, owner);
        Record bounded(*env, limits);
        // O(1) logical transfer and conversion scratch. The bounded built-in
        // key is charged with the fixed result. The spatial query stays in C++.
        constexpr auto bytes = sizeof(rgn::YieldDirective) + sizeof(rgn::YieldObservation)
                               + sizeof(rgn::MovementObservation) + sizeof(rgn::YieldSettings)
                               + yieldResultBytes + sizeof(std::uint64_t);
        if (amount(bounded.wide("maximumWireBytes")) < bytes)
            return yieldOutcome(*env, NeighborKind::memoryLimit, nullptr, 0, 0);
        Record rule(*env, directive);
        const auto mode =
            yieldMode(*env, rule.object("mode", "Lrgn/motion/steering/modes/YieldSteering$Mode;"));
        const auto conflict =
            geometry::bounds(*env, rule.object("conflict", "Lrgn/geometry/Bounds;"));
        if (!mode || !conflict)
            return yieldOutcome(*env, NeighborKind::invalidInput, nullptr, 0, bytes);
        std::optional<rgn::Vec3> waitingPoint;
        if (const auto point =
                optionalValue(*env, rule.object("waitingPoint", "Ljava/util/Optional;"))) {
            const auto type = checked(*env, env->FindClass("rgn/geometry/Vec3"));
            requireInstance(*env, point, type);
            waitingPoint = geometry::vector(*env, point);
        }
        Record input(*env, request);
        Record settings(
            *env, input.object("settings", "Lrgn/motion/steering/modes/YieldSteering$Settings;"));
        const auto self = observed(*env, input);
        const auto time = epoch(*env, input);
        rgn::WorkBudget work(amount(bounded.wide("work")));
        const auto result =
            rgn::evaluateYield(snapshot,
                               {revision(*env, rule, "interaction"),
                                revision(*env, rule, "population"),
                                {std::bit_cast<std::uint64_t>(rule.wide("yielding"))},
                                {std::bit_cast<std::uint64_t>(rule.wide("priority"))},
                                *conflict,
                                *mode,
                                rule.flag("released"),
                                waitingPoint},
                               {self,
                                static_cast<std::size_t>(input.integer("selfIndex")),
                                revision(*env, input, "expectedInteraction"),
                                time},
                               {settings.number("holdRadius"), settings.number("clearanceHorizon")},
                               work);
        jobject value{};
        if (result.preference) {
            const auto& preference = *result.preference;
            value = construct(
                *env,
                "rgn/motion/steering/modes/YieldSteering$Preference",
                "(Lrgn/motion/steering/modes/YieldSteering$Action;Ljava/util/Optional;JLrgn/motion/steering/Steering$Epoch;)V",
                enumValue(*env,
                          "rgn/motion/steering/modes/YieldSteering$Action",
                          actionName(preference.action),
                          "Lrgn/motion/steering/modes/YieldSteering$Action;"),
                optional(*env,
                         preference.steering ? yieldGuidance(*env, *preference.steering) : nullptr),
                static_cast<jlong>(preference.possibleBlockers),
                epochValue(*env, time));
        }
        return yieldOutcome(*env, result.status, value, work.used(), bytes);
    });
}
