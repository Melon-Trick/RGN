// Generated from C++ contracts. Do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/search/raw/query.h"
namespace rgn_java::jni::navigation::raw::values {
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
struct Codec<rgn::SearchPresence> {
    static rgn::SearchPresence read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/navigation/search/RevisableSearchGraph$Presence"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn::SearchSourceStatus>(
                env, input.object("status", "Lrgn/navigation/search/SearchSpace$Availability;")),
            input.flag("present")};
    }
    static jobject copy(JNIEnv& env, const rgn::SearchPresence& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.status);
        auto field1 = static_cast<jboolean>(value.present ? JNI_TRUE : JNI_FALSE);
        return frame.pop(construct(env,
                                   "rgn/navigation/search/RevisableSearchGraph$Presence",
                                   "(Lrgn/navigation/search/SearchSpace$Availability;Z)V",
                                   field0,
                                   field1));
    }
};
template <>
struct Codec<rgn::SearchBound> {
    static rgn::SearchBound read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/RevisableSearchGraph$Bound"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn::SearchSourceStatus>(
                env, input.object("status", "Lrgn/navigation/search/SearchSpace$Availability;")),
            input.number("value")};
    }
    static jobject copy(JNIEnv& env, const rgn::SearchBound& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.status);
        auto field1 = value.value;
        return frame.pop(construct(env,
                                   "rgn/navigation/search/RevisableSearchGraph$Bound",
                                   "(Lrgn/navigation/search/SearchSpace$Availability;D)V",
                                   field0,
                                   field1));
    }
};
template <>
struct Codec<rgn::SearchArc> {
    static rgn::SearchArc read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/RevisableSearchGraph$Arc"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {rgn::SearchState{std::bit_cast<std::uint64_t>(input.wide("from"))},
                rgn::SearchState{std::bit_cast<std::uint64_t>(input.wide("target"))},
                rgn::SearchAction{std::bit_cast<std::uint64_t>(input.wide("action"))},
                input.number("cost"),
                input.integer("priority")};
    }
    static jobject copy(JNIEnv& env, const rgn::SearchArc& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = std::bit_cast<jlong>(value.from.value);
        auto field1 = std::bit_cast<jlong>(value.target.value);
        auto field2 = std::bit_cast<jlong>(value.action.value);
        auto field3 = value.cost;
        auto field4 = value.priority;
        return frame.pop(construct(env,
                                   "rgn/navigation/search/RevisableSearchGraph$Arc",
                                   "(JJJDI)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4));
    }
};
template <>
struct Codec<rgn::SearchAdjacency> {
    static rgn::SearchAdjacency read(JNIEnv& env, jobject value) {
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/RevisableSearchGraph$Adjacency",
                        "OUTGOING",
                        "Lrgn/navigation/search/RevisableSearchGraph$Adjacency;"))
            return rgn::SearchAdjacency::outgoing;
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/RevisableSearchGraph$Adjacency",
                        "INCOMING",
                        "Lrgn/navigation/search/RevisableSearchGraph$Adjacency;"))
            return rgn::SearchAdjacency::incoming;
        throw std::invalid_argument("Unknown callback enum");
    }
    static jobject copy(JNIEnv& env, rgn::SearchAdjacency value) {
        switch (value) {
            case rgn::SearchAdjacency::outgoing:
                return enumValue(env,
                                 "rgn/navigation/search/RevisableSearchGraph$Adjacency",
                                 "OUTGOING",
                                 "Lrgn/navigation/search/RevisableSearchGraph$Adjacency;");
            case rgn::SearchAdjacency::incoming:
                return enumValue(env,
                                 "rgn/navigation/search/RevisableSearchGraph$Adjacency",
                                 "INCOMING",
                                 "Lrgn/navigation/search/RevisableSearchGraph$Adjacency;");
        }
        throw std::invalid_argument("Unknown native enum");
    }
};
template <>
struct Codec<rgn::IncrementalSearchRequest> {
    static rgn::IncrementalSearchRequest read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/IncrementalQuery$Request"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {rgn::SearchState{std::bit_cast<std::uint64_t>(input.wide("initial"))},
                rgn::SearchState{std::bit_cast<std::uint64_t>(input.wide("terminal"))},
                readValue<rgn::SourceRevision>(env,
                                               input.object("revision", "Lrgn/support/Revision;"))};
    }
    static jobject copy(JNIEnv& env, const rgn::IncrementalSearchRequest& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = std::bit_cast<jlong>(value.initial.value);
        auto field1 = std::bit_cast<jlong>(value.terminal.value);
        auto field2 = copyValue(env, value.revision);
        return frame.pop(construct(env,
                                   "rgn/navigation/search/IncrementalQuery$Request",
                                   "(JJLrgn/support/Revision;)V",
                                   field0,
                                   field1,
                                   field2));
    }
};
template <>
struct Codec<rgn::IncrementalSearchLimits> {
    static rgn::IncrementalSearchLimits read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/IncrementalQuery$Limits"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {countValue<std::size_t>(input.wide("maximumStates")),
                countValue<std::size_t>(input.wide("maximumQueuedEntries")),
                countValue<std::size_t>(input.wide("maximumRetainedBytes")),
                countValue<std::size_t>(input.wide("maximumScratchBytes")),
                countValue<std::size_t>(input.wide("maximumChangedStates"))};
    }
    static jobject copy(JNIEnv& env, const rgn::IncrementalSearchLimits& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.maximumStates);
        auto field1 = countValue(value.maximumQueuedEntries);
        auto field2 = countValue(value.maximumRetainedBytes);
        auto field3 = countValue(value.maximumScratchBytes);
        auto field4 = countValue(value.maximumChangedStates);
        return frame.pop(construct(env,
                                   "rgn/navigation/search/IncrementalQuery$Limits",
                                   "(JJJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4));
    }
};
template <>
struct Codec<rgn::SearchStatistics> {
    static rgn::SearchStatistics read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(env, env.FindClass("rgn/navigation/search/SearchQuery$Statistics"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {countValue<std::uint64_t>(input.wide("work")),
                countValue<std::uint64_t>(input.wide("sourceCalls")),
                countValue<std::uint64_t>(input.wide("expansions")),
                countValue<std::uint64_t>(input.wide("generated")),
                countValue<std::uint64_t>(input.wide("staleEntries")),
                countValue<std::size_t>(input.wide("states")),
                countValue<std::size_t>(input.wide("queued")),
                countValue<std::size_t>(input.wide("residentBytes")),
                countValue<std::size_t>(input.wide("peakBytes")),
                countValue<std::size_t>(input.wide("controlBytes"))};
    }
    static jobject copy(JNIEnv& env, const rgn::SearchStatistics& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.work);
        auto field1 = countValue(value.sourceCalls);
        auto field2 = countValue(value.expansions);
        auto field3 = countValue(value.generated);
        auto field4 = countValue(value.staleEntries);
        auto field5 = countValue(value.states);
        auto field6 = countValue(value.queued);
        auto field7 = countValue(value.residentBytes);
        auto field8 = countValue(value.peakBytes);
        auto field9 = countValue(value.controlBytes);
        return frame.pop(construct(env,
                                   "rgn/navigation/search/SearchQuery$Statistics",
                                   "(JJJJJJJJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4,
                                   field5,
                                   field6,
                                   field7,
                                   field8,
                                   field9));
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
struct Codec<rgn::SearchReport> {
    static rgn::SearchReport read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/search/RawValues$Search"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn::SourceRevision>(env, input.object("revision", "Lrgn/support/Revision;")),
            readValue<rgn::SearchStatus>(
                env, input.object("status", "Lrgn/navigation/search/SearchQuery$Phase;")),
            countValue<std::size_t>(input.wide("pathSize")),
            input.number("cost"),
            readValue<rgn::SearchStatistics>(
                env, input.object("statistics", "Lrgn/navigation/search/SearchQuery$Statistics;")),
            input.flag("incompleteCoverage")};
    }
    static jobject copy(JNIEnv& env, const rgn::SearchReport& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.revision);
        auto field1 = copyValue(env, value.status);
        auto field2 = countValue(value.pathSize);
        auto field3 = value.cost;
        auto field4 = copyValue(env, value.statistics);
        auto field5 = static_cast<jboolean>(value.incompleteCoverage ? JNI_TRUE : JNI_FALSE);
        return frame.pop(construct(
            env,
            "rgn/internal/jni/navigation/search/RawValues$Search",
            "(Lrgn/support/Revision;Lrgn/navigation/search/SearchQuery$Phase;JDLrgn/navigation/search/SearchQuery$Statistics;Z)V",
            field0,
            field1,
            field2,
            field3,
            field4,
            field5));
    }
};
template <>
struct Codec<rgn::IncrementalSearchReport> {
    static rgn::IncrementalSearchReport read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/search/RawValues$Incremental"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn::SearchReport>(
                env,
                input.object("search", "Lrgn/internal/jni/navigation/search/RawValues$Search;")),
            readValue<rgn::SourceRevision>(env, input.object("graph", "Lrgn/support/Revision;")),
            countValue<std::uint64_t>(input.wide("episode")),
            countValue<std::uint64_t>(input.wide("totalWork")),
            countValue<std::size_t>(input.wide("peakScratchBytes")),
            countValue<std::size_t>(input.wide("pendingChangedStates"))};
    }
    static jobject copy(JNIEnv& env, const rgn::IncrementalSearchReport& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.search);
        auto field1 = copyValue(env, value.graph);
        auto field2 = countValue(value.episode);
        auto field3 = countValue(value.totalWork);
        auto field4 = countValue(value.peakScratchBytes);
        auto field5 = countValue(value.pendingChangedStates);
        return frame.pop(construct(
            env,
            "rgn/internal/jni/navigation/search/RawValues$Incremental",
            "(Lrgn/internal/jni/navigation/search/RawValues$Search;Lrgn/support/Revision;JJJJ)V",
            field0,
            field1,
            field2,
            field3,
            field4,
            field5));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::raw::Limits> {
    static rgn_java::jni::navigation::raw::Limits read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/search/RawValues$Limits"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {countValue<std::uint64_t>(input.wide("work")),
                countValue<std::size_t>(input.wide("maximumKeyBytes")),
                countValue<std::size_t>(input.wide("maximumOutputBytes")),
                countValue<std::size_t>(input.wide("maximumCallbackBytes")),
                countValue<std::size_t>(input.wide("maximumWireBytes")),
                countValue<std::size_t>(input.wide("maximumControlBytes")),
                input.integer("maximumPathSteps")};
    }
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::raw::Limits& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.work);
        auto field1 = countValue(value.maximumKeyBytes);
        auto field2 = countValue(value.maximumOutputBytes);
        auto field3 = countValue(value.maximumCallbackBytes);
        auto field4 = countValue(value.maximumWireBytes);
        auto field5 = countValue(value.maximumControlBytes);
        auto field6 = value.maximumPathSteps;
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/search/RawValues$Limits",
                                   "(JJJJJJI)V",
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
struct Codec<rgn_java::jni::navigation::raw::Controls> {
    static rgn_java::jni::navigation::raw::Controls read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/search/RawValues$Controls"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {countValue<std::size_t>(input.wide("peerBytes")),
                countValue<std::size_t>(input.wide("staticSourceBytes")),
                countValue<std::size_t>(input.wide("graphBytes")),
                countValue<std::size_t>(input.wide("grantBytes"))};
    }
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::raw::Controls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        auto field1 = countValue(value.staticSourceBytes);
        auto field2 = countValue(value.graphBytes);
        auto field3 = countValue(value.grantBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/search/RawValues$Controls",
                                   "(JJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::raw::Metrics> {
    static rgn_java::jni::navigation::raw::Metrics read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/search/RawValues$Metrics"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {countValue<std::uint64_t>(input.wide("grantWork")),
                countValue<std::size_t>(input.wide("outputPeakBytes")),
                countValue<std::size_t>(input.wide("controlBytes")),
                countValue<std::size_t>(input.wide("wireBytes"))};
    }
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::raw::Metrics& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.grantWork);
        auto field1 = countValue(value.outputPeakBytes);
        auto field2 = countValue(value.controlBytes);
        auto field3 = countValue(value.wireBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/search/RawValues$Metrics",
                                   "(JJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::raw::StaticReport> {
    static rgn_java::jni::navigation::raw::StaticReport read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(
            env, env.FindClass("rgn/internal/jni/navigation/search/RawValues$StaticReport"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn_java::jni::navigation::factory::OperationStatus>(
                env, input.object("status", "Lrgn/support/Status;")),
            readValue<rgn::SearchReport>(
                env,
                input.object("search", "Lrgn/internal/jni/navigation/search/RawValues$Search;")),
            readValue<rgn_java::jni::navigation::raw::Metrics>(
                env,
                input.object("metrics", "Lrgn/internal/jni/navigation/search/RawValues$Metrics;")),
            optionalValue(env, input.object("failure", "Ljava/util/Optional;"))};
    }
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::raw::StaticReport& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.status);
        auto field1 = copyValue(env, value.search);
        auto field2 = copyValue(env, value.metrics);
        auto field3 = optional(env, value.failure);
        return frame.pop(construct(
            env,
            "rgn/internal/jni/navigation/search/RawValues$StaticReport",
            "(Lrgn/support/Status;Lrgn/internal/jni/navigation/search/RawValues$Search;Lrgn/internal/jni/navigation/search/RawValues$Metrics;Ljava/util/Optional;)V",
            field0,
            field1,
            field2,
            field3));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::raw::IncrementalReport> {
    static rgn_java::jni::navigation::raw::IncrementalReport read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(
            env, env.FindClass("rgn/internal/jni/navigation/search/RawValues$IncrementalReport"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn_java::jni::navigation::factory::OperationStatus>(
                env, input.object("status", "Lrgn/support/Status;")),
            readValue<rgn::IncrementalSearchReport>(
                env,
                input.object("search",
                             "Lrgn/internal/jni/navigation/search/RawValues$Incremental;")),
            readValue<rgn_java::jni::navigation::raw::Metrics>(
                env,
                input.object("metrics", "Lrgn/internal/jni/navigation/search/RawValues$Metrics;")),
            optionalValue(env, input.object("failure", "Ljava/util/Optional;"))};
    }
    static jobject copy(JNIEnv& env,
                        const rgn_java::jni::navigation::raw::IncrementalReport& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.status);
        auto field1 = copyValue(env, value.search);
        auto field2 = copyValue(env, value.metrics);
        auto field3 = optional(env, value.failure);
        return frame.pop(construct(
            env,
            "rgn/internal/jni/navigation/search/RawValues$IncrementalReport",
            "(Lrgn/support/Status;Lrgn/internal/jni/navigation/search/RawValues$Incremental;Lrgn/internal/jni/navigation/search/RawValues$Metrics;Ljava/util/Optional;)V",
            field0,
            field1,
            field2,
            field3));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::raw::Operation> {
    static rgn_java::jni::navigation::raw::Operation read(JNIEnv& env, jobject value) {
        if (enumMatches(env,
                        value,
                        "rgn/internal/jni/navigation/search/RawValues$Operation",
                        "READ",
                        "Lrgn/internal/jni/navigation/search/RawValues$Operation;"))
            return rgn_java::jni::navigation::raw::Operation::read;
        if (enumMatches(env,
                        value,
                        "rgn/internal/jni/navigation/search/RawValues$Operation",
                        "ADVANCE",
                        "Lrgn/internal/jni/navigation/search/RawValues$Operation;"))
            return rgn_java::jni::navigation::raw::Operation::advance;
        if (enumMatches(env,
                        value,
                        "rgn/internal/jni/navigation/search/RawValues$Operation",
                        "CANCEL",
                        "Lrgn/internal/jni/navigation/search/RawValues$Operation;"))
            return rgn_java::jni::navigation::raw::Operation::cancel;
        throw std::invalid_argument("Unknown callback enum");
    }
    static jobject copy(JNIEnv& env, rgn_java::jni::navigation::raw::Operation value) {
        switch (value) {
            case rgn_java::jni::navigation::raw::Operation::read:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/RawValues$Operation",
                                 "READ",
                                 "Lrgn/internal/jni/navigation/search/RawValues$Operation;");
            case rgn_java::jni::navigation::raw::Operation::advance:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/RawValues$Operation",
                                 "ADVANCE",
                                 "Lrgn/internal/jni/navigation/search/RawValues$Operation;");
            case rgn_java::jni::navigation::raw::Operation::cancel:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/RawValues$Operation",
                                 "CANCEL",
                                 "Lrgn/internal/jni/navigation/search/RawValues$Operation;");
        }
        throw std::invalid_argument("Unknown native enum");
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
