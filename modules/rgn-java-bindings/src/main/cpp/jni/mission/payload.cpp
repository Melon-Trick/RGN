// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "payload.h"
#include "values.h"
#include <array>

namespace rgn_java::jni::mission {
namespace {
using Kind = rgn::MissionValueKind;
constexpr char valueSignature[] = "Lrgn/mission/MissionValue;";
constexpr char unitType[] = "rgn/mission/MissionValue$Unit";
constexpr char booleanType[] = "rgn/mission/MissionValue$BooleanValue";
constexpr char integerType[] = "rgn/mission/MissionValue$IntegerValue";
constexpr char realType[] = "rgn/mission/MissionValue$RealValue";
constexpr char eventIdType[] = "rgn/mission/MissionEvent$Id";
constexpr char eventIdSignature[] = "Lrgn/mission/MissionEvent$Id;";
constexpr char factIdSignature[] = "Lrgn/mission/MissionFact$Id;";

bool instanceOf(JNIEnv& env, jobject value, const char* typeName) {
    const auto type = checked(env, env.FindClass(typeName));
    const bool matches = env.IsInstanceOf(value, type);
    env.DeleteLocalRef(type);
    return matches;
}
}

std::uint64_t readId(JNIEnv& env, jobject value) {
    return std::bit_cast<std::uint64_t>(Record(env, value).wide("value"));
}

rgn::MissionValueKind readKind(JNIEnv& env, jobject value) {
    constexpr std::array kinds{std::pair{Kind::unit, "UNIT"},
                               std::pair{Kind::boolean, "BOOLEAN"},
                               std::pair{Kind::integer, "INTEGER"},
                               std::pair{Kind::real, "REAL"}};
    for (const auto& [kind, name] : kinds)
        if (enumMatches(env,
                        value,
                        "rgn/mission/MissionValue$Kind",
                        name,
                        "Lrgn/mission/MissionValue$Kind;"))
            return kind;
    throw std::invalid_argument("Unknown mission value kind");
}

rgn::MissionValue readPayload(JNIEnv& env, jobject value) {
    required(env, value);
    if (instanceOf(env, value, unitType))
        return std::monostate{};
    if (instanceOf(env, value, booleanType))
        return Record(env, value).flag("value");
    if (instanceOf(env, value, integerType))
        return static_cast<std::int64_t>(Record(env, value).wide("value"));
    if (instanceOf(env, value, realType))
        return Record(env, value).number("value");
    throw std::invalid_argument("Unknown mission payload");
}

std::optional<rgn::MissionValue> readOptionalPayload(JNIEnv& env, jobject value) {
    const auto current = optionalValue(env, value);
    if (!current)
        return {};
    return readPayload(env, current);
}

jobject payload(JNIEnv& env, const rgn::MissionValue& value) {
    if (std::holds_alternative<std::monostate>(value))
        return enumValue(env, unitType, "INSTANCE", "Lrgn/mission/MissionValue$Unit;");
    if (const auto* flag = std::get_if<bool>(&value))
        return construct(env, booleanType, "(Z)V", static_cast<jboolean>(*flag));
    if (const auto* integer = std::get_if<std::int64_t>(&value))
        return construct(env, integerType, "(J)V", static_cast<jlong>(*integer));
    return construct(env, realType, "(D)V", std::get<double>(value));
}

rgn::MissionEvent readEvent(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {{readId(env, input.object("id", eventIdSignature))},
            readPayload(env, input.object("value", valueSignature))};
}

jobject event(JNIEnv& env, const rgn::MissionEvent& value) {
    return construct(env,
                     "rgn/mission/MissionEvent",
                     "(Lrgn/mission/MissionEvent$Id;Lrgn/mission/MissionValue;)V",
                     construct(env, eventIdType, "(J)V", std::bit_cast<jlong>(value.id.value)),
                     payload(env, value.value));
}

rgn::MissionFactWrite readWrite(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {{readId(env, input.object("id", factIdSignature))},
            readOptionalPayload(env, input.object("value", "Ljava/util/Optional;"))};
}

jobject factReading(JNIEnv& env, const rgn::MissionFactReading& value) {
    return construct(env,
                     "rgn/mission/MissionFact$Reading",
                     "(Lrgn/mission/MissionStatus;Ljava/util/Optional;)V",
                     status(env, value.status),
                     optional(env, value.value ? payload(env, *value.value) : nullptr));
}

rgn::MissionInstanceLimits readInstanceLimits(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {size(input.wide("maximumQueuedEvents")),
            size(input.wide("maximumBytes")),
            size(input.wide("maximumScratchBytes")),
            size(input.wide("maximumActiveTimers")),
            size(input.wide("maximumSubmachineDepth"))};
}
}
