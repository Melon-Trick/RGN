// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "changes.h"
#include "../values.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_search_NativeChanges.h"
#include <rgn/support/quota_resource.h>
#include <array>
#include <algorithm>
#include <bit>
#include <string_view>
#include <vector>

namespace rgn_java::jni::navigation {
namespace {
ChangesPeer& peer(jlong handle) {
    return *reinterpret_cast<ChangesPeer*>(static_cast<std::uintptr_t>(handle));
}
jobject statistics(JNIEnv& env, const rgn::SearchChangeStatistics& value) {
    return construct(env,
                     "rgn/internal/jni/navigation/search/NativeChanges$Statistics",
                     "(JJJJJJ)V",
                     static_cast<jlong>(value.work),
                     static_cast<jlong>(value.inputStates),
                     static_cast<jlong>(value.changedStates),
                     static_cast<jlong>(value.residentBytes),
                     static_cast<jlong>(value.peakBytes),
                     static_cast<jlong>(value.quotaControlBytes));
}
const char* code(rgn::SearchChangeStatus value) {
    using enum rgn::SearchChangeStatus;
    switch (value) {
        case ready:
            return "READY";
        case invalidRevision:
            return "INVALID";
        case stateLimit:
        case memoryLimit:
            return "MEMORY_LIMIT";
        case workLimit:
            return "WORK_LIMIT";
        case allocationFailure:
            return "ALLOCATION_FAILURE";
        case resourceFailure:
            return "NATIVE_FAILURE";
    }
    throw std::logic_error("Unknown change status");
}
jobject build(JNIEnv& env,
              rgn::SearchChangeStatus result,
              std::uint64_t work,
              std::size_t peak,
              std::optional<rgn::SearchChangeStatistics> facts = {},
              std::optional<rgn::SearchChangeSet> value = {}) {
    reserveLocals(env);
    constexpr std::array phases{"READY",
                                "INVALID_REVISION",
                                "STATE_LIMIT",
                                "WORK_LIMIT",
                                "MEMORY_LIMIT",
                                "ALLOCATION_FAILURE",
                                "RESOURCE_FAILURE"};
    const auto report = construct(
        env,
        "rgn/internal/jni/navigation/search/NativeChanges$Report",
        "(Lrgn/support/Status;Lrgn/navigation/search/SearchChanges$Phase;JJJLjava/util/Optional;)V",
        status(env, code(result)),
        enumValue(env,
                  "rgn/navigation/search/SearchChanges$Phase",
                  facts ? phases.at(static_cast<std::size_t>(result)) : "NOT_STARTED",
                  "Lrgn/navigation/search/SearchChanges$Phase;"),
        static_cast<jlong>(work),
        static_cast<jlong>(peak),
        static_cast<jlong>(sizeof(ChangesPeer)),
        optional(env, facts ? statistics(env, *facts) : nullptr));
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/navigation/search/NativeChanges$Build",
            "(Lrgn/internal/jni/navigation/search/NativeChanges$Report;Ljava/util/Optional;)V",
            report,
            optional(env, owner));
    };
    return value ? publishPeer(env,
                               std::make_unique<ChangesPeer>(ChangesPeer{std::move(*value)}),
                               [&](jlong address) {
                                   return finish(
                                       construct(env,
                                                 "rgn/internal/jni/navigation/search/NativeChanges",
                                                 "(J)V",
                                                 address));
                               })
                 : finish(nullptr);
}
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_search_NativeChanges_createValue(
    JNIEnv* env, jclass, jobject from, jobject to, jlongArray input, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounded(*env, limits);
        if (navigation::size(bounded.wide("maximumHandleBytes")) < sizeof(navigation::ChangesPeer))
            return navigation::build(*env, rgn::SearchChangeStatus::memoryLimit, 0, 0);
        const auto n = static_cast<std::size_t>(env->GetArrayLength(input));
        pending(*env);
        const auto maximum = navigation::size(bounded.wide("maximumInputStates"));
        if (n > maximum)
            return navigation::build(*env, rgn::SearchChangeStatus::stateLimit, 0, 0);
        rgn::WorkBudget work(navigation::size(bounded.wide("work")));
        rgn::QuotaResource memory(navigation::size(bounded.wide("inputBytes")),
                                  *std::pmr::new_delete_resource());
        try {
            if (!work.consume(n))
                return navigation::build(
                    *env, rgn::SearchChangeStatus::workLimit, work.used(), memory.peak());
            std::pmr::vector<rgn::SearchState> states(n, &memory);
            // N inputs: O(N) conversion / O(N) capped native staging. Fixed-size
            // JNI array blocks avoid pinning/copying an unbounded JVM array.
            // Kernel sorting/deduplication has its own explicit caps and work.
            std::array<jlong, 64> block;
            for (std::size_t i = 0; i < n;) {
                const auto count = std::min(block.size(), n - i);
                env->GetLongArrayRegion(
                    input, static_cast<jsize>(i), static_cast<jsize>(count), block.data());
                pending(*env);
                for (std::size_t j = 0; j < count; ++j)
                    states[i + j] = {std::bit_cast<std::uint64_t>(block[j])};
                i += count;
            }
            const auto result = rgn::SearchChangeSetBuilder{}.states(states).build(
                movement::readRevision(*env, from),
                movement::readRevision(*env, to),
                {maximum, navigation::size(bounded.wide("maximumBytes"))},
                work,
                *std::pmr::new_delete_resource());
            return navigation::build(
                *env, result.status, work.used(), memory.peak(), result.statistics, result.changes);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return navigation::build(
                *env, rgn::SearchChangeStatus::memoryLimit, work.used(), memory.peak());
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_search_NativeChanges_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto& value = navigation::peer(handle).value;
        return construct(
            *env,
            "rgn/internal/jni/navigation/search/NativeChanges$Info",
            "(Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/internal/jni/navigation/search/NativeChanges$Statistics;)V",
            movement::revision(*env, value.from()),
            movement::revision(*env, value.to()),
            navigation::statistics(*env, value.statistics()));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_search_NativeChanges_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong cap) {
    return invoke<jobject>(*env, [&] {
        if (navigation::size(cap) < sizeof(navigation::ChangesPeer))
            return navigation::build(*env, rgn::SearchChangeStatus::memoryLimit, 0, 0);
        const auto& value = navigation::peer(handle).value;
        return navigation::build(
            *env, rgn::SearchChangeStatus::ready, 0, 0, value.statistics(), value);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_search_NativeChanges_statesValue(
    JNIEnv* env, jclass, jlong handle, jlong begin, jint count, jlong credits, jlong bytes) {
    return invoke<jobject>(*env, [&] {
        const auto states = navigation::peer(handle).value.states();
        const auto first = navigation::size(begin), n = navigation::size(count);
        rgn::WorkBudget work(navigation::size(credits));
        const char* code = "READY";
        if (first > states.size() || n > states.size() - first)
            code = "INVALID";
        else if (n > navigation::size(bytes) / sizeof(jlong))
            code = "MEMORY_LIMIT";
        else if (!work.consume(n))
            code = "WORK_LIMIT";
        const auto result =
            checked(*env, env->NewLongArray(code == std::string_view{"READY"} ? count : 0));
        if (code == std::string_view{"READY"}) {
            // K outputs: O(K) writes, O(1) stack; JVM/header/allocator costs excluded.
            std::array<jlong, 64> block;
            for (std::size_t i = 0; i < n;) {
                const auto copied = std::min(block.size(), n - i);
                for (std::size_t j = 0; j < copied; ++j)
                    block[j] = std::bit_cast<jlong>(states[first + i + j].value);
                env->SetLongArrayRegion(
                    result, static_cast<jsize>(i), static_cast<jsize>(copied), block.data());
                pending(*env);
                i += copied;
            }
        }
        return construct(*env,
                         "rgn/internal/jni/navigation/search/NativeChanges$Page",
                         "(Lrgn/support/Status;J[J)V",
                         status(*env, code),
                         static_cast<jlong>(work.used()),
                         result);
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_search_NativeChanges_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &navigation::peer(handle);
        return true;
    });
}
