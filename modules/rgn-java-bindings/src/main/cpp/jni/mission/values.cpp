// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include <array>

namespace rgn_java::jni::mission {
namespace {
using Status = rgn::DecisionStatus;
using Truth = rgn::ConditionTruth;
constexpr char statusType[] = "rgn/mission/MissionStatus";
constexpr char statusSignature[] = "Lrgn/mission/MissionStatus;";
constexpr char truthType[] = "rgn/mission/MissionCondition$Truth";
constexpr char truthSignature[] = "Lrgn/mission/MissionCondition$Truth;";
constexpr std::array statuses{std::pair{Status::ready, "READY"},
                              std::pair{Status::waitingForObservation, "WAITING_FOR_OBSERVATION"},
                              std::pair{Status::invalidInput, "INVALID_INPUT"},
                              std::pair{Status::refused, "REFUSED"},
                              std::pair{Status::nodeLimit, "NODE_LIMIT"},
                              std::pair{Status::depthLimit, "DEPTH_LIMIT"},
                              std::pair{Status::branchLimit, "BRANCH_LIMIT"},
                              std::pair{Status::workLimit, "WORK_LIMIT"},
                              std::pair{Status::memoryLimit, "MEMORY_LIMIT"},
                              std::pair{Status::allocationFailure, "ALLOCATION_FAILURE"},
                              std::pair{Status::callbackFailure, "CALLBACK_FAILURE"}};
constexpr std::array truths{std::pair{Truth::falseValue, "FALSE"},
                            std::pair{Truth::trueValue, "TRUE"},
                            std::pair{Truth::unknown, "UNKNOWN"}};

template <class Enum, std::size_t count>
const char* name(const std::array<std::pair<Enum, const char*>, count>& names, Enum value) {
    for (const auto& [entry, label] : names)
        if (value == entry)
            return label;
    throw std::invalid_argument("Unexpected native mission value");
}

template <class Enum, std::size_t count>
Enum readEnum(JNIEnv& env,
              jobject value,
              const char* type,
              const char* signature,
              const std::array<std::pair<Enum, const char*>, count>& names) {
    for (const auto& [entry, label] : names)
        if (enumMatches(env, value, type, label, signature))
            return entry;
    throw std::invalid_argument("Unexpected Java mission value");
}
}

std::size_t size(jlong value) {
    if (!std::in_range<std::size_t>(value))
        throw std::invalid_argument("Invalid native mission quota");
    return static_cast<std::size_t>(value);
}

jobject status(JNIEnv& env, rgn::DecisionStatus value) {
    return enumValue(env, statusType, name(statuses, value), statusSignature);
}

rgn::DecisionStatus readStatus(JNIEnv& env, jobject value) {
    return readEnum(env, value, statusType, statusSignature, statuses);
}

jobject statistics(JNIEnv& env, rgn::DecisionStatistics value) {
    return construct(env,
                     "rgn/mission/MissionStatistics",
                     "(JJ)V",
                     static_cast<jlong>(value.work),
                     static_cast<jlong>(value.peakScratchBytes));
}

jobject reading(JNIEnv& env, rgn::ConditionReading value) {
    const auto truth = value.truth
                           ? enumValue(env, truthType, name(truths, *value.truth), truthSignature)
                           : nullptr;
    return construct(env,
                     "rgn/mission/MissionCondition$Reading",
                     "(Lrgn/mission/MissionStatus;Ljava/util/Optional;)V",
                     status(env, value.status),
                     optional(env, truth));
}

rgn::ConditionReading readReading(JNIEnv& env, jobject value) {
    Record input(env, value);
    const auto outcome = readStatus(env, input.object("status", statusSignature));
    const auto truth = optionalValue(env, input.object("truth", "Ljava/util/Optional;"));
    if (!truth)
        return {outcome, {}};
    return {outcome, readEnum(env, truth, truthType, truthSignature, truths)};
}
}
