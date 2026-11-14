// Generated from the C++ declarations; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/search/changes.h"
namespace rgn_java::jni::generated {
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
struct Codec<rgn::SearchChangeStatistics> {
    static jobject copy(JNIEnv& env, const rgn::SearchChangeStatistics& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.work);
        auto field1 = countValue(value.inputStates);
        auto field2 = countValue(value.changedStates);
        auto field3 = countValue(value.residentBytes);
        auto field4 = countValue(value.peakBytes);
        auto field5 = countValue(value.quotaControlBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/search/NativeChanges$Statistics",
                                   "(JJJJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4,
                                   field5));
    }
};
template <>
struct Codec<rgn::SearchChangeStatus> {
    static jobject copy(JNIEnv& env, rgn::SearchChangeStatus value) {
        switch (value) {
            case rgn::SearchChangeStatus::ready:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$BuildStatus",
                                 "READY",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$BuildStatus;");
            case rgn::SearchChangeStatus::invalidRevision:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$BuildStatus",
                                 "INVALID_REVISION",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$BuildStatus;");
            case rgn::SearchChangeStatus::stateLimit:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$BuildStatus",
                                 "STATE_LIMIT",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$BuildStatus;");
            case rgn::SearchChangeStatus::workLimit:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$BuildStatus",
                                 "WORK_LIMIT",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$BuildStatus;");
            case rgn::SearchChangeStatus::memoryLimit:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$BuildStatus",
                                 "MEMORY_LIMIT",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$BuildStatus;");
            case rgn::SearchChangeStatus::allocationFailure:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$BuildStatus",
                                 "ALLOCATION_FAILURE",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$BuildStatus;");
            case rgn::SearchChangeStatus::resourceFailure:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$BuildStatus",
                                 "RESOURCE_FAILURE",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$BuildStatus;");
        }
        throw std::invalid_argument("Unknown native enum");
    }
};
template <>
struct Codec<rgn_java::jni::navigation::ChangesLimits> {
    static rgn_java::jni::navigation::ChangesLimits read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/search/NativeChanges$Limits"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {countValue<std::size_t>(input.wide("maximumInputStates")),
                countValue<std::size_t>(input.wide("inputBytes")),
                countValue<std::size_t>(input.wide("maximumBytes")),
                countValue<std::uint64_t>(input.wide("work")),
                countValue<std::size_t>(input.wide("maximumHandleBytes"))};
    }
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::ChangesLimits& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.maximumInputStates);
        auto field1 = countValue(value.inputBytes);
        auto field2 = countValue(value.maximumBytes);
        auto field3 = countValue(value.work);
        auto field4 = countValue(value.maximumHandleBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/search/NativeChanges$Limits",
                                   "(JJJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::ChangesInfo> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::ChangesInfo& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.from);
        auto field1 = copyValue(env, value.to);
        auto field2 = copyValue(env, value.statistics);
        return frame.pop(construct(
            env,
            "rgn/internal/jni/navigation/search/NativeChanges$Info",
            "(Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/internal/jni/navigation/search/NativeChanges$Statistics;)V",
            field0,
            field1,
            field2));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::ChangesControls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::ChangesControls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        auto field1 = countValue(value.createWireBytes);
        auto field2 = countValue(value.inspectWireBytes);
        auto field3 = countValue(value.stateBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/search/NativeChanges$Controls",
                                   "(JJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::ChangesReport> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::ChangesReport& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.status);
        auto field1 = countValue(value.work);
        auto field2 = countValue(value.conversionPeakBytes);
        auto field3 = countValue(value.handleBytes);
        auto field4 = copyValue(env, value.statistics);
        auto field5 = countValue(value.wireBytes);
        return frame.pop(construct(
            env,
            "rgn/internal/jni/navigation/search/NativeChanges$Report",
            "(Lrgn/internal/jni/navigation/search/NativeChanges$BuildStatus;JJJLjava/util/Optional;J)V",
            field0,
            field1,
            field2,
            field3,
            field4,
            field5));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::ChangesBuild> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::ChangesBuild& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto report = copyValue(env, value.report);
        auto finish = [&](jobject owner) {
            return construct(
                env,
                "rgn/internal/jni/navigation/search/NativeChanges$Build",
                "(Lrgn/internal/jni/navigation/search/NativeChanges$Report;Ljava/util/Optional;)V",
                report,
                optional(env, owner));
        };
        if (!value.changes)
            return frame.pop(finish(nullptr));
        return frame.pop(publishPeer(
            env,
            std::make_unique<rgn_java::jni::navigation::ChangesPeer>(*value.changes),
            [&](jlong handle) {
                auto owner = construct(
                    env, "rgn/internal/jni/navigation/search/NativeChanges", "(J)V", handle);
                return finish(owner);
            }));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::ChangesPageStatus> {
    static jobject copy(JNIEnv& env, rgn_java::jni::navigation::ChangesPageStatus value) {
        switch (value) {
            case rgn_java::jni::navigation::ChangesPageStatus::ready:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$PageStatus",
                                 "READY",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$PageStatus;");
            case rgn_java::jni::navigation::ChangesPageStatus::invalidRange:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$PageStatus",
                                 "INVALID_RANGE",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$PageStatus;");
            case rgn_java::jni::navigation::ChangesPageStatus::memoryLimit:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$PageStatus",
                                 "MEMORY_LIMIT",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$PageStatus;");
            case rgn_java::jni::navigation::ChangesPageStatus::workLimit:
                return enumValue(env,
                                 "rgn/internal/jni/navigation/search/NativeChanges$PageStatus",
                                 "WORK_LIMIT",
                                 "Lrgn/internal/jni/navigation/search/NativeChanges$PageStatus;");
        }
        throw std::invalid_argument("Unknown native enum");
    }
};
template <>
struct Codec<rgn_java::jni::navigation::ChangesPage> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::ChangesPage& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = copyValue(env, value.status);
        auto field1 = countValue(value.work);
        auto field2 = copyLongArray(env, value.states.size(), [&](std::size_t i) {
            return std::bit_cast<jlong>(value.states[i].value);
        });
        return frame.pop(
            construct(env,
                      "rgn/internal/jni/navigation/search/NativeChanges$Page",
                      "(Lrgn/internal/jni/navigation/search/NativeChanges$PageStatus;J[J)V",
                      field0,
                      field1,
                      field2));
    }
};
}
