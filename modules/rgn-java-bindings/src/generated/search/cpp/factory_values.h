// Generated from C++ contracts. Do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/search/factory.h"
namespace rgn_java::jni::navigation::factory::values {
using rgn_java::jni::generated::countValue;
template <class T>
struct Codec;
template <class T>
T readValue(JNIEnv& env, jobject value) {
    return Codec<T>::read(env, value);
}
template <class T>
jobject copyValue(JNIEnv& env, const T& value) {
    return Codec<T>::copy(env, value);
}
inline std::optional<rgn::SearchAction> readAction(JNIEnv& env, jobject value) {
    auto type = checked(env, env.FindClass("java/util/OptionalLong"));
    requireInstance(env, value, type);
    auto present = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    auto get = checked(env, env.GetMethodID(type, "getAsLong", "()J"));
    auto has = env.CallBooleanMethod(value, present);
    pending(env);
    if (!has)
        return {};
    auto bits = env.CallLongMethod(value, get);
    pending(env);
    return rgn::SearchAction{std::bit_cast<std::uint64_t>(bits)};
}
inline jobject copyAction(JNIEnv& env, const std::optional<rgn::SearchAction>& value) {
    auto type = checked(env, env.FindClass("java/util/OptionalLong"));
    auto method = checked(env,
                          env.GetStaticMethodID(type,
                                                value ? "of" : "empty",
                                                value ? "(J)Ljava/util/OptionalLong;"
                                                      : "()Ljava/util/OptionalLong;"));
    return checked(
        env,
        value ? env.CallStaticObjectMethod(type, method, std::bit_cast<jlong>(value->value))
              : env.CallStaticObjectMethod(type, method));
}
template <class Registry>
std::shared_ptr<const Registry> readRegistryRole(
    JNIEnv& env, jobject input, std::shared_ptr<const Registry> RegistryPeer::* member) {
    auto object = optionalValue(env, input);
    if (!object)
        return {};
    auto value =
        readPeer<RegistryPeer>(env, object, "rgn/internal/jni/navigation/search/NativeRegistries")
        .*member;
    if (!value)
        throw std::invalid_argument("Missing selected registry role");
    return value;
}
template <>
struct Codec<rgn::SourceRevision> {
    static rgn::SourceRevision read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/support/Revision"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {std::bit_cast<std::uint64_t>(input.wide("identity")),
                std::bit_cast<std::uint64_t>(input.wide("revision"))};
    }
    static jobject copy(JNIEnv& env, const rgn::SourceRevision& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = std::bit_cast<jlong>(value.identity);
        auto field1 = std::bit_cast<jlong>(value.revision);
        return frame.pop(construct(env, "rgn/support/Revision", "(JJ)V", field0, field1));
    }
};
template <>
struct Codec<rgn::SearchLimits> {
    static rgn::SearchLimits read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/SearchQuery$Limits"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {countValue<std::size_t>(input.wide("maximumStates")),
                countValue<std::size_t>(input.wide("maximumQueuedEntries")),
                countValue<std::size_t>(input.wide("maximumBytes"))};
    }
    static jobject copy(JNIEnv& env, const rgn::SearchLimits& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.maximumStates);
        auto field1 = countValue(value.maximumQueuedEntries);
        auto field2 = countValue(value.maximumBytes);
        return frame.pop(construct(
            env, "rgn/navigation/search/SearchQuery$Limits", "(JJJ)V", field0, field1, field2));
    }
};
template <>
struct Codec<rgn::SearchStatus> {
    static rgn::SearchStatus read(JNIEnv& env, jobject value) {
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "IN_PROGRESS",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::inProgress;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "FOUND",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::found;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "NO_PATH",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::noPath;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "WORK_LIMIT",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::workLimit;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "MEMORY_LIMIT",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::memoryLimit;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "STATE_LIMIT",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::stateLimit;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "FRONTIER_LIMIT",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::frontierLimit;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "MISSING_DATA",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::missingData;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "STALE",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::stale;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "UNSUPPORTED",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::unsupported;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "INVALID_SOURCE",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::invalidSource;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "CANCELLED",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::cancelled;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "ALLOCATION_FAILURE",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::allocationFailure;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "CALLBACK_FAILURE",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::callbackFailure;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchQuery$Phase",
                        "NUMERIC_RANGE",
                        "Lrgn/navigation/search/SearchQuery$Phase;"))
            return rgn::SearchStatus::numericRange;
        throw std::invalid_argument("Unknown callback enum");
    }
    static jobject copy(JNIEnv& env, rgn::SearchStatus value) {
        switch (value) {
            case rgn::SearchStatus::inProgress:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "IN_PROGRESS",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::found:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "FOUND",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::noPath:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "NO_PATH",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::workLimit:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "WORK_LIMIT",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::memoryLimit:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "MEMORY_LIMIT",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::stateLimit:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "STATE_LIMIT",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::frontierLimit:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "FRONTIER_LIMIT",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::missingData:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "MISSING_DATA",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::stale:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "STALE",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::unsupported:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "UNSUPPORTED",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::invalidSource:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "INVALID_SOURCE",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::cancelled:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "CANCELLED",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::allocationFailure:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "ALLOCATION_FAILURE",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::callbackFailure:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "CALLBACK_FAILURE",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
            case rgn::SearchStatus::numericRange:
                return enumValue(env,
                                 "rgn/navigation/search/SearchQuery$Phase",
                                 "NUMERIC_RANGE",
                                 "Lrgn/navigation/search/SearchQuery$Phase;");
        }
        throw std::invalid_argument("Unknown native enum");
    }
};
template <>
struct Codec<rgn::SearchSourceStatus> {
    static rgn::SearchSourceStatus read(JNIEnv& env, jobject value) {
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "READY",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::ready;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "MISSING_DATA",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::missingData;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "UNSUPPORTED",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::unsupported;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "INVALID",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::invalid;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "WORK_LIMIT",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::workLimit;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "MEMORY_LIMIT",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::memoryLimit;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "STATE_LIMIT",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::stateLimit;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "STALE",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::stale;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "ALLOCATION_FAILURE",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::allocationFailure;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "CALLBACK_FAILURE",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::callbackFailure;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        "NUMERIC_RANGE",
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return rgn::SearchSourceStatus::numericRange;
        throw std::invalid_argument("Unknown callback enum");
    }
    static jobject copy(JNIEnv& env, rgn::SearchSourceStatus value) {
        switch (value) {
            case rgn::SearchSourceStatus::ready:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "READY",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
            case rgn::SearchSourceStatus::missingData:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "MISSING_DATA",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
            case rgn::SearchSourceStatus::unsupported:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "UNSUPPORTED",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
            case rgn::SearchSourceStatus::invalid:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "INVALID",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
            case rgn::SearchSourceStatus::workLimit:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "WORK_LIMIT",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
            case rgn::SearchSourceStatus::memoryLimit:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "MEMORY_LIMIT",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
            case rgn::SearchSourceStatus::stateLimit:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "STATE_LIMIT",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
            case rgn::SearchSourceStatus::stale:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "STALE",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
            case rgn::SearchSourceStatus::allocationFailure:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "ALLOCATION_FAILURE",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
            case rgn::SearchSourceStatus::callbackFailure:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "CALLBACK_FAILURE",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
            case rgn::SearchSourceStatus::numericRange:
                return enumValue(env,
                                 "rgn/navigation/search/SearchSpace$Availability",
                                 "NUMERIC_RANGE",
                                 "Lrgn/navigation/search/SearchSpace$Availability;");
        }
        throw std::invalid_argument("Unknown native enum");
    }
};
template <>
struct Codec<rgn::SearchEvaluation> {
    static rgn::SearchEvaluation read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/SearchSpace$Evaluation"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn::SearchSourceStatus>(
                env, input.object("status", "Lrgn/navigation/search/SearchSpace$Availability;")),
            input.flag("goal"),
            input.number("heuristic")};
    }
    static jobject copy(JNIEnv& env, const rgn::SearchEvaluation& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.status);
        auto field1 = static_cast<jboolean>(value.goal ? JNI_TRUE : JNI_FALSE);
        auto field2 = value.heuristic;
        return frame.pop(construct(env,
                                   "rgn/navigation/search/SearchSpace$Evaluation",
                                   "(Lrgn/navigation/search/SearchSpace$Availability;ZD)V",
                                   field0,
                                   field1,
                                   field2));
    }
};
template <>
struct Codec<rgn::SearchTransition> {
    static rgn::SearchTransition read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/SearchSpace$Transition"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {rgn::SearchState{std::bit_cast<std::uint64_t>(input.wide("target"))},
                rgn::SearchAction{std::bit_cast<std::uint64_t>(input.wide("action"))},
                input.number("cost"),
                input.integer("priority")};
    }
    static jobject copy(JNIEnv& env, const rgn::SearchTransition& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = std::bit_cast<jlong>(value.target.value);
        auto field1 = std::bit_cast<jlong>(value.action.value);
        auto field2 = value.cost;
        auto field3 = value.priority;
        return frame.pop(construct(env,
                                   "rgn/navigation/search/SearchSpace$Transition",
                                   "(JJDI)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3));
    }
};
template <>
struct Codec<rgn::SearchPathStep> {
    static rgn::SearchPathStep read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/SearchQuery$Step"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {rgn::SearchState{std::bit_cast<std::uint64_t>(input.wide("state"))},
                readAction(env, input.object("action", "Ljava/util/OptionalLong;")),
                input.number("cost")};
    }
    static jobject copy(JNIEnv& env, const rgn::SearchPathStep& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = std::bit_cast<jlong>(value.state.value);
        auto field1 = copyAction(env, value.action);
        auto field2 = value.cost;
        return frame.pop(construct(env,
                                   "rgn/navigation/search/SearchQuery$Step",
                                   "(JLjava/util/OptionalLong;D)V",
                                   field0,
                                   field1,
                                   field2));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::factory::AlgorithmInput> {
    static rgn_java::jni::navigation::factory::AlgorithmInput read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/SearchAlgorithm$Input"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn::SourceRevision>(env, input.object("revision", "Lrgn/support/Revision;")),
            std::bit_cast<std::uint64_t>(input.wide("initial")),
            readValue<rgn::SearchLimits>(
                env, input.object("limits", "Lrgn/navigation/search/SearchQuery$Limits;"))};
    }
    static jobject copy(JNIEnv& env,
                        const rgn_java::jni::navigation::factory::AlgorithmInput& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.revision);
        auto field1 = std::bit_cast<jlong>(value.initial);
        auto field2 = copyValue(env, value.limits);
        return frame.pop(
            construct(env,
                      "rgn/navigation/search/SearchAlgorithm$Input",
                      "(Lrgn/support/Revision;JLrgn/navigation/search/SearchQuery$Limits;)V",
                      field0,
                      field1,
                      field2));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::factory::AlgorithmSnapshot> {
    static rgn_java::jni::navigation::factory::AlgorithmSnapshot read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/SearchAlgorithm$Snapshot"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn::SourceRevision>(env, input.object("revision", "Lrgn/support/Revision;")),
            readValue<rgn::SearchStatus>(
                env, input.object("phase", "Lrgn/navigation/search/SearchQuery$Phase;")),
            countValue<std::size_t>(input.wide("pathSize")),
            input.number("cost"),
            countValue<std::size_t>(input.wide("states")),
            countValue<std::size_t>(input.wide("queued")),
            countValue<std::uint64_t>(input.wide("staleEntries"))};
    }
    static jobject copy(JNIEnv& env,
                        const rgn_java::jni::navigation::factory::AlgorithmSnapshot& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.revision);
        auto field1 = copyValue(env, value.phase);
        auto field2 = countValue(value.pathSize);
        auto field3 = value.cost;
        auto field4 = countValue(value.states);
        auto field5 = countValue(value.queued);
        auto field6 = countValue(value.staleEntries);
        return frame.pop(
            construct(env,
                      "rgn/navigation/search/SearchAlgorithm$Snapshot",
                      "(Lrgn/support/Revision;Lrgn/navigation/search/SearchQuery$Phase;JDJJJ)V",
                      field0,
                      field1,
                      field2,
                      field3,
                      field4,
                      field5,
                      field6));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::factory::RegistryLimits> {
    static rgn_java::jni::navigation::factory::RegistryLimits read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/SearchRegistry$Limits"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {countValue<std::size_t>(input.wide("maximumStrategies")),
                countValue<std::size_t>(input.wide("maximumKeyBytes")),
                countValue<std::uint64_t>(input.wide("work")),
                countValue<std::size_t>(input.wide("maximumWireBytes")),
                countValue<std::size_t>(input.wide("maximumCallbackBytes")),
                input.integer("maximumLiveQueries")};
    }
    static jobject copy(JNIEnv& env,
                        const rgn_java::jni::navigation::factory::RegistryLimits& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.maximumStrategies);
        auto field1 = countValue(value.maximumKeyBytes);
        auto field2 = countValue(value.work);
        auto field3 = countValue(value.maximumWireBytes);
        auto field4 = countValue(value.maximumCallbackBytes);
        auto field5 = value.maximumLiveQueries;
        return frame.pop(construct(env,
                                   "rgn/navigation/search/SearchRegistry$Limits",
                                   "(JJJJJI)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4,
                                   field5));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::factory::DelegationLimits> {
    static rgn_java::jni::navigation::factory::DelegationLimits read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/navigation/search/SearchRegistry$DelegationLimits"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {countValue<std::uint64_t>(input.wide("maximumQueries")),
                countValue<std::uint64_t>(input.wide("maximumDepth")),
                countValue<std::size_t>(input.wide("maximumKeyBytes"))};
    }
    static jobject copy(JNIEnv& env,
                        const rgn_java::jni::navigation::factory::DelegationLimits& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.maximumQueries);
        auto field1 = countValue(value.maximumDepth);
        auto field2 = countValue(value.maximumKeyBytes);
        return frame.pop(construct(env,
                                   "rgn/navigation/search/SearchRegistry$DelegationLimits",
                                   "(JJJ)V",
                                   field0,
                                   field1,
                                   field2));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::factory::OperationStatus> {
    static rgn_java::jni::navigation::factory::OperationStatus read(JNIEnv& env, jobject value) {
        if (enumMatches(env, value, "rgn/support/Status", "READY", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::ready;
        if (enumMatches(env, value, "rgn/support/Status", "INVALID", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::invalid;
        if (enumMatches(env, value, "rgn/support/Status", "REFUSED", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::refused;
        if (enumMatches(env, value, "rgn/support/Status", "WORK_LIMIT", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::workLimit;
        if (enumMatches(env, value, "rgn/support/Status", "MEMORY_LIMIT", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::memoryLimit;
        if (enumMatches(
                env, value, "rgn/support/Status", "ALLOCATION_FAILURE", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::allocationFailure;
        if (enumMatches(
                env, value, "rgn/support/Status", "CALLBACK_FAILURE", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::callbackFailure;
        if (enumMatches(env, value, "rgn/support/Status", "UNSUPPORTED", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::unsupported;
        if (enumMatches(env, value, "rgn/support/Status", "MISSING_DATA", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::missingData;
        if (enumMatches(env, value, "rgn/support/Status", "STALE", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::stale;
        if (enumMatches(env, value, "rgn/support/Status", "CANCELLED", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::cancelled;
        if (enumMatches(env, value, "rgn/support/Status", "NUMERIC_RANGE", "Lrgn/support/Status;"))
            return rgn_java::jni::navigation::factory::OperationStatus::numericRange;
        throw std::invalid_argument("Unknown callback enum");
    }
    static jobject copy(JNIEnv& env, rgn_java::jni::navigation::factory::OperationStatus value) {
        switch (value) {
            case rgn_java::jni::navigation::factory::OperationStatus::ready:
                return enumValue(env, "rgn/support/Status", "READY", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::invalid:
                return enumValue(env, "rgn/support/Status", "INVALID", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::refused:
                return enumValue(env, "rgn/support/Status", "REFUSED", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::workLimit:
                return enumValue(env, "rgn/support/Status", "WORK_LIMIT", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::memoryLimit:
                return enumValue(env, "rgn/support/Status", "MEMORY_LIMIT", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::allocationFailure:
                return enumValue(
                    env, "rgn/support/Status", "ALLOCATION_FAILURE", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::callbackFailure:
                return enumValue(
                    env, "rgn/support/Status", "CALLBACK_FAILURE", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::unsupported:
                return enumValue(env, "rgn/support/Status", "UNSUPPORTED", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::missingData:
                return enumValue(env, "rgn/support/Status", "MISSING_DATA", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::stale:
                return enumValue(env, "rgn/support/Status", "STALE", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::cancelled:
                return enumValue(env, "rgn/support/Status", "CANCELLED", "Lrgn/support/Status;");
            case rgn_java::jni::navigation::factory::OperationStatus::numericRange:
                return enumValue(
                    env, "rgn/support/Status", "NUMERIC_RANGE", "Lrgn/support/Status;");
        }
        throw std::invalid_argument("Unknown native enum");
    }
};
template <>
struct Codec<rgn_java::jni::navigation::factory::RegistryReport> {
    static rgn_java::jni::navigation::factory::RegistryReport read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/search/FactoryValues$Report"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {readValue<rgn_java::jni::navigation::factory::OperationStatus>(
                    env, input.object("status", "Lrgn/support/Status;")),
                countValue<std::size_t>(input.wide("strategies")),
                countValue<std::size_t>(input.wide("keyBytes")),
                countValue<std::uint64_t>(input.wide("work")),
                countValue<std::size_t>(input.wide("controlBytes")),
                countValue<std::size_t>(input.wide("liveQueries")),
                countValue<std::uint64_t>(input.wide("retirementFailures")),
                countValue<std::size_t>(input.wide("wireBytes")),
                input.flag("captured")};
    }
    static jobject copy(JNIEnv& env,
                        const rgn_java::jni::navigation::factory::RegistryReport& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.status);
        auto field1 = countValue(value.strategies);
        auto field2 = countValue(value.keyBytes);
        auto field3 = countValue(value.work);
        auto field4 = countValue(value.controlBytes);
        auto field5 = countValue(value.liveQueries);
        auto field6 = countValue(value.retirementFailures);
        auto field7 = countValue(value.wireBytes);
        auto field8 = static_cast<jboolean>(value.captured ? JNI_TRUE : JNI_FALSE);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/search/FactoryValues$Report",
                                   "(Lrgn/support/Status;JJJJJJJZ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4,
                                   field5,
                                   field6,
                                   field7,
                                   field8));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::factory::RegistryControls> {
    static rgn_java::jni::navigation::factory::RegistryControls read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(
            env, env.FindClass("rgn/internal/jni/navigation/search/FactoryValues$Controls"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {countValue<std::size_t>(input.wide("peerBytes")),
                countValue<std::size_t>(input.wide("registryBytes")),
                countValue<std::size_t>(input.wide("createWireBytes")),
                countValue<std::size_t>(input.wide("reportWireBytes"))};
    }
    static jobject copy(JNIEnv& env,
                        const rgn_java::jni::navigation::factory::RegistryControls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        auto field1 = countValue(value.registryBytes);
        auto field2 = countValue(value.createWireBytes);
        auto field3 = countValue(value.reportWireBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/search/FactoryValues$Controls",
                                   "(JJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::factory::RegistryBuild> {
    static jobject copy(JNIEnv& env,
                        const rgn_java::jni::navigation::factory::RegistryBuild& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto code = copyValue(env, value.status);
        auto finish = [&](jobject peer) {
            return construct(env,
                             "rgn/internal/jni/navigation/search/NativeRegistries$Build",
                             "(Lrgn/support/Status;JJJJLjava/util/Optional;)V",
                             code,
                             countValue(value.handleBytes),
                             countValue(value.registryControlBytes),
                             countValue(value.work),
                             countValue(value.wireBytes),
                             optional(env, peer));
        };
        if (!value.state)
            return frame.pop(finish(nullptr));
        return frame.pop(publishPeer(env, makeRegistryPeer(value.state), [&](jlong handle) {
            return finish(construct(env,
                                    "rgn/internal/jni/navigation/search/NativeRegistries",
                                    "(JLrgn/internal/jni/navigation/search/FactoryLifecycle;)V",
                                    handle,
                                    lifecycle(value.state)));
        }));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::factory::DelegateBuild> {
    static rgn_java::jni::navigation::factory::DelegateBuild read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(
            env, env.FindClass("rgn/internal/jni/navigation/search/FactoryValues$DelegateBuild"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn_java::jni::navigation::factory::OperationStatus>(
                env, input.object("status", "Lrgn/support/Status;")),
            countValue<std::uint64_t>(input.wide("id")),
            readValue<rgn_java::jni::navigation::factory::AlgorithmSnapshot>(
                env, input.object("snapshot", "Lrgn/navigation/search/SearchAlgorithm$Snapshot;"))};
    }
    static jobject copy(JNIEnv& env,
                        const rgn_java::jni::navigation::factory::DelegateBuild& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.status);
        auto field1 = countValue(value.id);
        auto field2 = copyValue(env, value.snapshot);
        return frame.pop(
            construct(env,
                      "rgn/internal/jni/navigation/search/FactoryValues$DelegateBuild",
                      "(Lrgn/support/Status;JLrgn/navigation/search/SearchAlgorithm$Snapshot;)V",
                      field0,
                      field1,
                      field2));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::RegistrySelection> {
    static rgn_java::jni::navigation::RegistrySelection read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(
            env, env.FindClass("rgn/internal/jni/navigation/search/FactoryValues$Selection"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {readRegistryRole(
                    env, input.object("search", "Ljava/util/Optional;"), &RegistryPeer::search),
                readRegistryRole(
                    env, input.object("repair", "Ljava/util/Optional;"), &RegistryPeer::repair)};
    }
};
template <class T>
jobject copyScoped(JNIEnv& env, std::uint64_t token, const T& value) noexcept {
    LocalFrame frame(env, 64);
    auto result =
        frame.valid() ? invokeValue<jobject>(env, [&] { return copyValue(env, value); }) : nullptr;
    if (env.ExceptionCheck()) {
        failedConversion(token);
        if (auto* call = Call::current()) {
            call->capture(frame);
            call->rethrow();
        }
        return nullptr;
    }
    return frame.pop(result);
}
}
