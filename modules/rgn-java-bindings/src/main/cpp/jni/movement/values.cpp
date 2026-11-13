// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../geometry/values.h"
#include "../support/objects.h"
#include <algorithm>
#include <array>
#include <bit>
#include <utility>
#include <string_view>

namespace rgn_java::jni::movement {
namespace geo = geometry;
namespace {
using rgn::MovementStatus;
constexpr std::array statuses{std::pair{"READY", MovementStatus::ready},
                              std::pair{"REFUSED", MovementStatus::refused},
                              std::pair{"UNSUPPORTED", MovementStatus::unsupported},
                              std::pair{"INVALID_INPUT", MovementStatus::invalidInput},
                              std::pair{"INVALID_SETTINGS", MovementStatus::invalidSettings},
                              std::pair{"STALE", MovementStatus::stale},
                              std::pair{"WORK_LIMIT", MovementStatus::workLimit},
                              std::pair{"MEMORY_LIMIT", MovementStatus::memoryLimit},
                              std::pair{"ALLOCATION_FAILURE", MovementStatus::allocationFailure},
                              std::pair{"CALLBACK_FAILURE", MovementStatus::callbackFailure},
                              std::pair{"NUMERIC_RANGE", MovementStatus::numericRange},
                              std::pair{"MISSING_DATA", MovementStatus::missingData},
                              std::pair{"PHASE_LIMIT", MovementStatus::phaseLimit}};
constexpr std::array contacts{
    std::pair{"CONTINUOUS_SUPPORT", rgn::MovementContact::continuousSupport},
    std::pair{"ENDPOINT_SUPPORT", rgn::MovementContact::endpointSupport},
    std::pair{"TAKEOFF_AND_LANDING", rgn::MovementContact::takeoffAndLanding}};
jobject contact(JNIEnv& env, rgn::MovementContact value) {
    for (const auto& [name, kind] : contacts)
        if (value == kind)
            return enumValue(env, "rgn/movement/Contact", name, "Lrgn/movement/Contact;");
    throw std::invalid_argument("Unknown native contact");
}
rgn::MovementContact contact(JNIEnv& env, jobject value) {
    for (const auto& [name, kind] : contacts)
        if (enumMatches(env, value, "rgn/movement/Contact", name, "Lrgn/movement/Contact;"))
            return kind;
    throw std::invalid_argument("Unknown Java contact");
}
std::optional<std::uint64_t> optionalLong(JNIEnv& env, jobject value) {
    required(env, value);
    const auto type = checked(env, env.FindClass("java/util/OptionalLong"));
    const auto present = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    const auto hasValue = env.CallBooleanMethod(value, present);
    pending(env);
    std::optional<std::uint64_t> result;
    if (hasValue) {
        const auto getter = checked(env, env.GetMethodID(type, "getAsLong", "()J"));
        const auto number = env.CallLongMethod(value, getter);
        pending(env);
        result = std::bit_cast<std::uint64_t>(number);
    }
    env.DeleteLocalRef(type);
    return result;
}
rgn::MovementState state(JNIEnv& env, jobject value) {
    Record input(env, value);
    const auto support = optionalLong(env, input.object("support", "Ljava/util/OptionalLong;"));
    return {geo::vector(env, input.object("position", "Lrgn/geometry/Vec3;")),
            geo::vector(env, input.object("velocity", "Lrgn/geometry/Vec3;")),
            support ? std::optional{rgn::MovementSupport{*support}} : std::nullopt,
            std::bit_cast<std::uint64_t>(input.wide("hostState"))};
}
}
// Fixed-size records: O(1) native time/stack/local refs, no retained payload.
// JNI metadata, Java allocation/GC and caller model calculations are excluded.
// All 64-bit opaque IDs preserve their bits; enums use explicit identities.
jobject optionalLong(JNIEnv& env, std::optional<std::uint64_t> value) {
    const auto type = checked(env, env.FindClass("java/util/OptionalLong"));
    const auto method = checked(env,
                                env.GetStaticMethodID(type,
                                                      value ? "of" : "empty",
                                                      value ? "(J)Ljava/util/OptionalLong;"
                                                            : "()Ljava/util/OptionalLong;"));
    const auto result =
        checked(env,
                value ? env.CallStaticObjectMethod(type, method, std::bit_cast<jlong>(*value))
                      : env.CallStaticObjectMethod(type, method));
    env.DeleteLocalRef(type);
    return result;
}
jobject revision(JNIEnv& env, rgn::SourceRevision value) {
    return construct(env,
                     "rgn/support/Revision",
                     "(JJ)V",
                     std::bit_cast<jlong>(value.identity),
                     std::bit_cast<jlong>(value.revision));
}
jobject state(JNIEnv& env, const rgn::MovementState& value) {
    return construct(
        env,
        "rgn/movement/State",
        "(Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;Ljava/util/OptionalLong;J)V",
        geo::vector(env, value.position),
        geo::vector(env, value.velocity),
        optionalLong(env, value.support ? std::optional{value.support->value} : std::nullopt),
        std::bit_cast<jlong>(value.hostState));
}
jobject request(JNIEnv& env, const rgn::MovementRequest& value) {
    return construct(env,
                     "rgn/movement/MovementModel$Request",
                     "(Lrgn/movement/State;Lrgn/movement/State;JD)V",
                     state(env, value.initial),
                     state(env, value.terminal),
                     std::bit_cast<jlong>(value.body.value),
                     value.duration);
}
jobject candidate(JNIEnv& env, const rgn::MovementCandidate& value) {
    const auto& input = value.request();
    const auto& program = value.program();
    const auto phase = construct(
        env,
        "rgn/movement/MovementPhase",
        "(Lrgn/movement/State;Lrgn/movement/State;Lrgn/support/Revision;DDLrgn/movement/Contact;Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;J)V",
        state(env, input.initial),
        state(env, input.terminal),
        revision(env, value.modelRevision()),
        input.duration,
        program.cost,
        contact(env, program.contact),
        geo::vector(env, program.initialVelocityChange),
        geo::vector(env, program.terminalVelocityChange),
        std::bit_cast<jlong>(program.extension));
    return construct(env,
                     "rgn/movement/MovementModel$Candidate",
                     "(Lrgn/movement/MovementPhase;Lrgn/support/Revision;JI)V",
                     phase,
                     revision(env, value.sourceRevision()),
                     std::bit_cast<jlong>(input.body.value),
                     static_cast<jint>(program.priority));
}
CallbackStatus callbackStatus(JNIEnv& env, jobject value) {
    constexpr std::array values{std::pair{"READY", MovementStatus::ready},
                                std::pair{"COLLISION", MovementStatus::refused},
                                std::pair{"REFUSED", MovementStatus::refused},
                                std::pair{"UNSUPPORTED", MovementStatus::unsupported},
                                std::pair{"INVALID", MovementStatus::invalidInput},
                                std::pair{"STALE", MovementStatus::stale},
                                std::pair{"WORK_LIMIT", MovementStatus::workLimit},
                                std::pair{"MEMORY_LIMIT", MovementStatus::memoryLimit},
                                std::pair{"ALLOCATION_FAILURE", MovementStatus::allocationFailure},
                                std::pair{"NUMERIC_RANGE", MovementStatus::numericRange},
                                std::pair{"MISSING_DATA", MovementStatus::missingData}};
    for (const auto& [name, kind] : values)
        if (enumMatches(env, value, "rgn/support/Status", name, "Lrgn/support/Status;")) {
            const auto refusal =
                kind == MovementStatus::refused
                    ? (std::string_view(name) == "COLLISION" ? rgn::MovementRefusal::collision
                                                             : rgn::MovementRefusal::capability)
                : kind == MovementStatus::unsupported ? rgn::MovementRefusal::capability
                                                      : rgn::MovementRefusal::none;
            return {kind, refusal};
        }
    return {MovementStatus::callbackFailure, rgn::MovementRefusal::none};
}
MovementStatus movementStatus(JNIEnv& env, jobject value) {
    for (const auto& [name, kind] : statuses)
        if (enumMatches(
                env, value, "rgn/movement/MovementStatus", name, "Lrgn/movement/MovementStatus;"))
            return kind;
    return MovementStatus::callbackFailure;
}
jobject movementStatus(JNIEnv& env, MovementStatus value) {
    for (const auto& [name, kind] : statuses)
        if (value == kind)
            return enumValue(
                env, "rgn/movement/MovementStatus", name, "Lrgn/movement/MovementStatus;");
    throw std::invalid_argument("Unknown native movement status");
}
jobject publicStatus(JNIEnv& env, MovementStatus value) {
    if (value == MovementStatus::invalidInput || value == MovementStatus::invalidSettings)
        return status(env, "INVALID");
    if (value == MovementStatus::phaseLimit)
        return status(env, "MEMORY_LIMIT");
    for (const auto& [name, kind] : statuses)
        if (value == kind)
            return status(env, name);
    throw std::invalid_argument("Unknown native movement status");
}
rgn::MovementProgram program(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {geo::vector(env, input.object("initialVelocityChange", "Lrgn/geometry/Vec3;")),
            geo::vector(env, input.object("terminalVelocityChange", "Lrgn/geometry/Vec3;")),
            input.number("cost"),
            input.integer("priority"),
            contact(env, input.object("contact", "Lrgn/movement/Contact;")),
            std::bit_cast<std::uint64_t>(input.wide("extension"))};
}
std::optional<rgn::MovementSample> sample(JNIEnv& env, jobject value) {
    Record input(env, value);
    const auto configured = state(env, input.object("state", "Lrgn/movement/State;"));
    const auto acceleration = geo::vector(env, input.object("acceleration", "Lrgn/geometry/Vec3;"));
    const auto hasContact = input.flag("hasContact");
    if ((!hasContact && configured.support) || !configured.position.finite()
        || !configured.velocity.finite() || !acceleration.finite())
        return {};
    return rgn::MovementSample{
        configured.position,
        configured.velocity,
        acceleration,
        configured.hostState,
        hasContact ? std::optional{rgn::MovementSampleContact{configured.support}} : std::nullopt};
}
std::optional<rgn::MovementCubicReference>
reference(JNIEnv& env, jobject value, const rgn::MovementCandidate& candidate) {
    if (!value)
        return {};
    Record input(env, value);
    const rgn::MovementCubicReference result{
        {geo::vector(env, input.object("start", "Lrgn/geometry/Vec3;")),
         geo::vector(env, input.object("first", "Lrgn/geometry/Vec3;")),
         geo::vector(env, input.object("second", "Lrgn/geometry/Vec3;")),
         geo::vector(env, input.object("end", "Lrgn/geometry/Vec3;"))}};
    if (!std::ranges::all_of(result.controls, &rgn::Vec3::finite)
        || result.controls.front() != rgn::Vec3{}
        || result.controls.back()
               != candidate.request().terminal.position - candidate.request().initial.position)
        return {};
    return result;
}
rgn::SourceRevision readRevision(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {std::bit_cast<std::uint64_t>(input.wide("identity")),
            std::bit_cast<std::uint64_t>(input.wide("revision"))};
}
rgn::MovementState readState(JNIEnv& env, jobject value) {
    return state(env, value);
}
rgn::MovementRequest readRequest(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {readState(env, input.object("initial", "Lrgn/movement/State;")),
            readState(env, input.object("terminal", "Lrgn/movement/State;")),
            {std::bit_cast<std::uint64_t>(input.wide("body"))},
            input.number("duration")};
}
rgn::MovementContact readContact(JNIEnv& env, jobject value) {
    return contact(env, value);
}
jobject contactValue(JNIEnv& env, rgn::MovementContact value) {
    return contact(env, value);
}
namespace {
rgn::MovementInterval interval(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {input.number("minimum"), input.number("maximum")};
}
constexpr std::array refusals{std::pair{"NONE", rgn::MovementRefusal::none},
                              std::pair{"DURATION", rgn::MovementRefusal::duration},
                              std::pair{"RANGE", rgn::MovementRefusal::range},
                              std::pair{"VELOCITY", rgn::MovementRefusal::velocity},
                              std::pair{"ACCELERATION", rgn::MovementRefusal::acceleration},
                              std::pair{"LAUNCH", rgn::MovementRefusal::launch},
                              std::pair{"LANDING", rgn::MovementRefusal::landing},
                              std::pair{"SUPPORT", rgn::MovementRefusal::support},
                              std::pair{"COLLISION", rgn::MovementRefusal::collision},
                              std::pair{"CAPABILITY", rgn::MovementRefusal::capability},
                              std::pair{"COVERAGE", rgn::MovementRefusal::coverage},
                              std::pair{"ENDPOINT", rgn::MovementRefusal::endpoint}};
}
rgn::MovementDescription description(JNIEnv& env, jobject value) {
    Record input(env, value);
    const auto metricObject = input.object("metric", "Lrgn/movement/MovementMetric;");
    const auto metric = enumMatches(env,
                                    metricObject,
                                    "rgn/movement/MovementMetric",
                                    "SPATIAL",
                                    "Lrgn/movement/MovementMetric;")
                            ? rgn::MovementMetric::spatial
                        : enumMatches(env,
                                      metricObject,
                                      "rgn/movement/MovementMetric",
                                      "GRAVITY_PLANE",
                                      "Lrgn/movement/MovementMetric;")
                            ? rgn::MovementMetric::gravityPlane
                            : throw std::invalid_argument("Unknown movement metric");
    const auto endpointsObject = input.object("endpoints", "Lrgn/movement/EndpointSupport;");
    const auto endpoints = enumMatches(env,
                                       endpointsObject,
                                       "rgn/movement/EndpointSupport",
                                       "ANY",
                                       "Lrgn/movement/EndpointSupport;")
                               ? rgn::EndpointSupport::any
                           : enumMatches(env,
                                         endpointsObject,
                                         "rgn/movement/EndpointSupport",
                                         "REQUIRED",
                                         "Lrgn/movement/EndpointSupport;")
                               ? rgn::EndpointSupport::required
                           : enumMatches(env,
                                         endpointsObject,
                                         "rgn/movement/EndpointSupport",
                                         "FORBIDDEN",
                                         "Lrgn/movement/EndpointSupport;")
                               ? rgn::EndpointSupport::forbidden
                               : throw std::invalid_argument("Unknown endpoint support");
    const auto optional = input.object("maximumControlAcceleration", "Ljava/util/OptionalDouble;");
    required(env, optional);
    const auto type = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto present = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    const auto hasControl = env.CallBooleanMethod(optional, present);
    pending(env);
    std::optional<double> control;
    if (hasControl) {
        const auto getter = checked(env, env.GetMethodID(type, "getAsDouble", "()D"));
        control = env.CallDoubleMethod(optional, getter);
        pending(env);
    }
    env.DeleteLocalRef(type);
    std::optional<rgn::GravityTransfer> transfer;
    if (const auto object = optionalValue(env, input.object("transfer", "Ljava/util/Optional;"))) {
        Record source(env, object);
        transfer = rgn::GravityTransfer{
            interval(env,
                     source.object("departureVelocity", "Lrgn/movement/GravityTransfer$Interval;")),
            interval(env,
                     source.object("arrivalVelocity", "Lrgn/movement/GravityTransfer$Interval;")),
            interval(env,
                     source.object("initialChange", "Lrgn/movement/GravityTransfer$Interval;")),
            interval(env,
                     source.object("terminalChange", "Lrgn/movement/GravityTransfer$Interval;"))};
    }
    return {{input.number("maximumSpeed"),
             input.number("maximumAcceleration"),
             input.number("maximumRange"),
             input.number("maximumDuration")},
            metric,
            {input.number("costPerSecond"), input.number("fixedCost"), input.integer("priority")},
            readContact(env, input.object("contact", "Lrgn/movement/Contact;")),
            endpoints,
            transfer,
            control,
            input.flag("poseFromWorld")};
}
rgn::MovementBodyCheck bodyCheck(JNIEnv& env, jobject value) {
    Record input(env, value);
    const auto refusalObject = input.object("refusal", "Lrgn/movement/MovementRefusal;");
    const auto reason = readRefusal(env, refusalObject);
    const auto coverage = input.object("coverage", "Lrgn/movement/MovementCoverage;");
    const auto whole = enumMatches(env,
                                   coverage,
                                   "rgn/movement/MovementCoverage",
                                   "WHOLE_MOVEMENT",
                                   "Lrgn/movement/MovementCoverage;");
    if (!whole
        && !enumMatches(env,
                        coverage,
                        "rgn/movement/MovementCoverage",
                        "ENDPOINTS",
                        "Lrgn/movement/MovementCoverage;"))
        throw std::invalid_argument("Unknown movement coverage");
    return {movementStatus(env, input.object("detail", "Lrgn/movement/MovementStatus;")),
            reason,
            whole ? rgn::MovementCoverage::wholeMovement : rgn::MovementCoverage::endpoints,
            readRevision(env, input.object("source", "Lrgn/support/Revision;"))};
}
rgn::MovementRefusal readRefusal(JNIEnv& env, jobject value) {
    for (const auto& [name, kind] : refusals)
        if (enumMatches(
                env, value, "rgn/movement/MovementRefusal", name, "Lrgn/movement/MovementRefusal;"))
            return kind;
    throw std::invalid_argument("Unknown movement refusal");
}
rgn::MovementObservation readObservation(JNIEnv& env, jobject value) {
    Record input(env, value);
    const auto owner = optionalValue(env, input.object("owner", "Ljava/util/Optional;"));
    std::optional<rgn::SourceRevision> revision;
    if (owner) {
        const auto type = checked(env, env.FindClass("rgn/support/Revision"));
        requireInstance(env, owner, type);
        revision = readRevision(env, owner);
    }
    return {{std::bit_cast<std::uint64_t>(input.wide("body"))},
            readRevision(env, input.object("source", "Lrgn/support/Revision;")),
            std::bit_cast<std::uint64_t>(input.wide("version")),
            input.number("time"),
            readState(env, input.object("state", "Lrgn/movement/State;")),
            revision};
}
jobject observation(JNIEnv& env, const rgn::MovementObservation& value) {
    return construct(env,
                     "rgn/movement/Observation",
                     "(JLrgn/support/Revision;JDLrgn/movement/State;Ljava/util/Optional;)V",
                     std::bit_cast<jlong>(value.body.value),
                     revision(env, value.source),
                     std::bit_cast<jlong>(value.version),
                     value.time,
                     state(env, value.state),
                     optional(env, value.owner ? revision(env, *value.owner) : nullptr));
}
jobject refusal(JNIEnv& env, rgn::MovementRefusal value) {
    for (const auto& [name, kind] : refusals)
        if (value == kind)
            return enumValue(
                env, "rgn/movement/MovementRefusal", name, "Lrgn/movement/MovementRefusal;");
    throw std::invalid_argument("Unknown native movement refusal");
}
jobject bodyCheck(JNIEnv& env, const rgn::MovementBodyCheck& value) {
    return construct(
        env,
        "rgn/movement/MovementWorld$Check",
        "(Lrgn/movement/MovementStatus;Lrgn/movement/MovementRefusal;Lrgn/movement/MovementCoverage;Lrgn/support/Revision;)V",
        movementStatus(env, value.status),
        refusal(env, value.refusal),
        enumValue(env,
                  "rgn/movement/MovementCoverage",
                  value.coverage == rgn::MovementCoverage::wholeMovement ? "WHOLE_MOVEMENT"
                                                                         : "ENDPOINTS",
                  "Lrgn/movement/MovementCoverage;"),
        revision(env, value.source));
}
jobject sample(JNIEnv& env, const rgn::MovementSample& value) {
    return construct(env,
                     "rgn/movement/MovementModel$Sample",
                     "(Lrgn/movement/State;Lrgn/geometry/Vec3;Z)V",
                     state(env,
                           {value.position,
                            value.velocity,
                            value.contact ? value.contact->support : std::nullopt,
                            value.hostState}),
                     geo::vector(env, value.acceleration),
                     static_cast<jboolean>(value.contact.has_value()));
}
jobject description(JNIEnv& env, const rgn::MovementDescription& value) {
    const auto optionalType = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto optionalMethod = checked(
        env,
        env.GetStaticMethodID(optionalType,
                              value.maximumControlAcceleration ? "of" : "empty",
                              value.maximumControlAcceleration ? "(D)Ljava/util/OptionalDouble;"
                                                               : "()Ljava/util/OptionalDouble;"));
    const auto control =
        checked(env,
                value.maximumControlAcceleration
                    ? env.CallStaticObjectMethod(
                          optionalType, optionalMethod, *value.maximumControlAcceleration)
                    : env.CallStaticObjectMethod(optionalType, optionalMethod));
    env.DeleteLocalRef(optionalType);
    const auto intervalValue = [&](rgn::MovementInterval interval) {
        return construct(env,
                         "rgn/movement/GravityTransfer$Interval",
                         "(DD)V",
                         interval.minimum,
                         interval.maximum);
    };
    jobject transfer{};
    if (value.velocityTransfer) {
        const auto& t = *value.velocityTransfer;
        transfer = construct(
            env,
            "rgn/movement/GravityTransfer",
            "(Lrgn/movement/GravityTransfer$Interval;Lrgn/movement/GravityTransfer$Interval;Lrgn/movement/GravityTransfer$Interval;Lrgn/movement/GravityTransfer$Interval;)V",
            intervalValue(t.departureVelocity),
            intervalValue(t.arrivalVelocity),
            intervalValue(t.initialChange),
            intervalValue(t.terminalChange));
    }
    return construct(
        env,
        "rgn/movement/MovementDescription",
        "(DDDDDDILrgn/movement/MovementMetric;Lrgn/movement/Contact;Lrgn/movement/EndpointSupport;Ljava/util/OptionalDouble;ZLjava/util/Optional;)V",
        value.limits.maximumSpeed,
        value.limits.maximumAcceleration,
        value.limits.maximumRange,
        value.limits.maximumDuration,
        value.objective.costPerSecond,
        value.objective.fixedCost,
        static_cast<jint>(value.objective.priority),
        enumValue(env,
                  "rgn/movement/MovementMetric",
                  value.metric == rgn::MovementMetric::spatial ? "SPATIAL" : "GRAVITY_PLANE",
                  "Lrgn/movement/MovementMetric;"),
        contact(env, value.contact),
        enumValue(env,
                  "rgn/movement/EndpointSupport",
                  value.endpoints == rgn::EndpointSupport::any        ? "ANY"
                  : value.endpoints == rgn::EndpointSupport::required ? "REQUIRED"
                                                                      : "FORBIDDEN",
                  "Lrgn/movement/EndpointSupport;"),
        control,
        static_cast<jboolean>(value.poseFromWorld),
        optional(env, transfer));
}

}
