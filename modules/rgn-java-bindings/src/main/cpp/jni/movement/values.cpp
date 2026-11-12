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
}
