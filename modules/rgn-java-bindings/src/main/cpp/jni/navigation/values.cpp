// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../movement/values.h"
#include <array>
#include <bit>
#include <limits>

namespace rgn_java::jni::navigation {
std::size_t size(jlong value) {
    if (value < 0 || static_cast<std::uint64_t>(value) > std::numeric_limits<std::size_t>::max())
        throw std::invalid_argument("Invalid native navigation quota");
    return static_cast<std::size_t>(value);
}
void reserveLocals(JNIEnv& env) {
    checked(env, env.EnsureLocalCapacity(256) == JNI_OK ? jboolean{true} : jboolean{false});
}
jobject frameValue(JNIEnv& env, const rgn::NavigationFrameReport& value) {
    // O(1) value projection independent of steps and source size. The owner
    // report retains any callback failure, exactly as with ordinary advance().
    constexpr std::array stops{
        "UNSUPPORTED", "INVALID_LIMITS", "STEP_LIMIT", "TIME_LIMIT", "SETTLED"};
    auto stage = [&](const rgn::NavigationStageUsage& usage) {
        return construct(env,
                         "rgn/navigation/NavigationFrame$Usage",
                         "(JJ)V",
                         static_cast<jlong>(usage.credits),
                         static_cast<jlong>(usage.elapsed.count()));
    };
    const auto stop = enumValue(env,
                                "rgn/navigation/NavigationFrame$Stop",
                                stops.at(static_cast<std::size_t>(value.stop)),
                                "Lrgn/navigation/NavigationFrame$Stop;");
    const auto limits = construct(env,
                                  "rgn/navigation/NavigationFrame$Limits",
                                  "(JJ)V",
                                  static_cast<jlong>(value.limits.maximumSteps),
                                  static_cast<jlong>(value.limits.maximumElapsed.count()));
    const auto memory = value.memory ? construct(env,
                                                 "rgn/navigation/NavigationFrame$Memory",
                                                 "(JJJ)V",
                                                 static_cast<jlong>(value.memory->limit),
                                                 static_cast<jlong>(value.memory->resident),
                                                 static_cast<jlong>(value.memory->peak))
                                     : nullptr;
    return construct(
        env,
        "rgn/navigation/NavigationFrame",
        "(Lrgn/navigation/NavigationFrame$Stop;Lrgn/navigation/NavigationFrame$Limits;JJ"
        "Lrgn/navigation/NavigationFrame$Usage;Lrgn/navigation/NavigationFrame$Usage;"
        "Lrgn/navigation/NavigationFrame$Usage;JJLjava/util/Optional;ZZ)V",
        stop,
        limits,
        static_cast<jlong>(value.steps),
        static_cast<jlong>(value.elapsed.count()),
        stage(value.preparation),
        stage(value.repair),
        stage(value.validation),
        static_cast<jlong>(value.workLimit),
        static_cast<jlong>(value.workUsed),
        optional(env, memory),
        static_cast<jboolean>(value.validationPending),
        static_cast<jboolean>(value.overran()));
}
jobject frameResult(JNIEnv& env, jobject report, const rgn::NavigationFrameReport& value) {
    return construct(env,
                     "rgn/navigation/NavigationFrame$Result",
                     "(Ljava/lang/Object;Lrgn/navigation/NavigationFrame;)V",
                     report,
                     frameValue(env, value));
}
jobject sessionStatus(JNIEnv& env, const rgn::NavigationSessionReport& value) {
    switch (value.phase) {
        case rgn::NavigationSessionPhase::planning:
            return status(env, "PLANNING");
        case rgn::NavigationSessionPhase::ready:
            return status(env, "READY");
        case rgn::NavigationSessionPhase::noPath:
            return status(env, "NO_PATH");
        case rgn::NavigationSessionPhase::cancelled:
            return status(env, "CANCELLED");
        case rgn::NavigationSessionPhase::failed:
            return value.problem.issue == rgn::NavigationIssue::search
                       ? searchStatusValue(env, value.search.search.status)
                       : statusValue(env, value.problem);
    }
    throw std::logic_error("Unknown session phase");
}
rgn::SearchSourceStatus readAvailability(JNIEnv& env, jobject value) {
    constexpr std::array names{"READY",
                               "MISSING_DATA",
                               "UNSUPPORTED",
                               "INVALID",
                               "WORK_LIMIT",
                               "MEMORY_LIMIT",
                               "STATE_LIMIT",
                               "STALE",
                               "ALLOCATION_FAILURE",
                               "CALLBACK_FAILURE",
                               "NUMERIC_RANGE"};
    for (std::size_t index = 0; index < names.size(); ++index)
        if (enumMatches(env,
                        value,
                        "rgn/navigation/search/SearchSpace$Availability",
                        names[index],
                        "Lrgn/navigation/search/SearchSpace$Availability;"))
            return static_cast<rgn::SearchSourceStatus>(index);
    throw std::invalid_argument("Unknown source availability");
}
jobject problem(JNIEnv& env, const rgn::NavigationProblem& value) {
    constexpr std::array issues{"NONE",
                                "INVALID_SETTINGS",
                                "INVALID_INPUT",
                                "SOURCE",
                                "STRATEGY",
                                "SEARCH",
                                "PATH",
                                "MOVEMENT",
                                "STALE",
                                "WORK_LIMIT",
                                "MEMORY_LIMIT",
                                "ALLOCATION_FAILURE",
                                "CALLBACK_FAILURE",
                                "UNSUPPORTED",
                                "NO_PATH"};
    constexpr std::array sources{"READY",
                                 "MISSING_DATA",
                                 "UNSUPPORTED",
                                 "INVALID",
                                 "WORK_LIMIT",
                                 "MEMORY_LIMIT",
                                 "STATE_LIMIT",
                                 "STALE",
                                 "ALLOCATION_FAILURE",
                                 "CALLBACK_FAILURE",
                                 "NUMERIC_RANGE"};
    constexpr std::array creations{
        "READY", "UNKNOWN_STRATEGY", "INVALID_FACTORY", "ALLOCATION_FAILURE", "CALLBACK_FAILURE"};
    return construct(
        env,
        "rgn/internal/jni/navigation/NavigationValues$Problem",
        "(Lrgn/internal/jni/navigation/NavigationValues$Issue;Lrgn/navigation/search/SearchSpace$Availability;Lrgn/internal/jni/navigation/NavigationValues$Creation;Lrgn/movement/MovementStatus;Lrgn/movement/MovementRefusal;)V",
        enumValue(env,
                  "rgn/internal/jni/navigation/NavigationValues$Issue",
                  issues.at(static_cast<std::size_t>(value.issue)),
                  "Lrgn/internal/jni/navigation/NavigationValues$Issue;"),
        enumValue(env,
                  "rgn/navigation/search/SearchSpace$Availability",
                  sources.at(static_cast<std::size_t>(value.source)),
                  "Lrgn/navigation/search/SearchSpace$Availability;"),
        enumValue(env,
                  "rgn/internal/jni/navigation/NavigationValues$Creation",
                  creations.at(static_cast<std::size_t>(value.strategy)),
                  "Lrgn/internal/jni/navigation/NavigationValues$Creation;"),
        movement::movementStatus(env, value.movement),
        movement::refusal(env, value.refusal));
}
jobject statusValue(JNIEnv& env, const rgn::NavigationProblem& value) {
    using enum rgn::NavigationIssue;
    switch (value.issue) {
        case none:
            return status(env, "READY");
        case invalidSettings:
        case invalidInput:
            return status(env, "INVALID");
        case source: {
            constexpr std::array codes{"INVALID",
                                       "MISSING_DATA",
                                       "UNSUPPORTED",
                                       "INVALID",
                                       "WORK_LIMIT",
                                       "MEMORY_LIMIT",
                                       "MEMORY_LIMIT",
                                       "STALE",
                                       "ALLOCATION_FAILURE",
                                       "CALLBACK_FAILURE",
                                       "NUMERIC_RANGE"};
            return status(env, codes.at(static_cast<std::size_t>(value.source)));
        }
        case strategy: {
            constexpr std::array codes{"NATIVE_FAILURE",
                                       "UNSUPPORTED",
                                       "NATIVE_FAILURE",
                                       "ALLOCATION_FAILURE",
                                       "CALLBACK_FAILURE"};
            return status(env, codes.at(static_cast<std::size_t>(value.strategy)));
        }
        case movement:
            return value.movement == rgn::MovementStatus::ready
                       ? status(env, "NATIVE_FAILURE")
                       : movement::publicStatus(env, value.movement);
        case stale:
            return status(env, "STALE");
        case workLimit:
            return status(env, "WORK_LIMIT");
        case memoryLimit:
            return status(env, "MEMORY_LIMIT");
        case allocationFailure:
            return status(env, "ALLOCATION_FAILURE");
        case callbackFailure:
            return status(env, "CALLBACK_FAILURE");
        case unsupported:
            return status(env, "UNSUPPORTED");
        case noPath:
            return status(env, "NO_PATH");
        case search:
        case path:
            return status(env, "NATIVE_FAILURE");
    }
    throw std::logic_error("Unknown navigation issue");
}
jobject statusValue(JNIEnv& env, const rgn::NavigationReport& value) {
    switch (value.phase) {
        case rgn::NavigationPhase::planning:
            return status(env, "PLANNING");
        case rgn::NavigationPhase::ready:
            return status(env, "READY");
        case rgn::NavigationPhase::cancelled:
            return status(env, "CANCELLED");
        case rgn::NavigationPhase::failed:
            break;
    }
    if (value.problem.issue != rgn::NavigationIssue::search)
        return statusValue(env, value.problem);
    return searchStatusValue(env, value.search.status);
}
jobject searchStatusValue(JNIEnv& env, rgn::SearchStatus value) {
    constexpr std::array codes{"PLANNING",
                               "READY",
                               "NO_PATH",
                               "WORK_LIMIT",
                               "MEMORY_LIMIT",
                               "MEMORY_LIMIT",
                               "MEMORY_LIMIT",
                               "MISSING_DATA",
                               "STALE",
                               "UNSUPPORTED",
                               "INVALID",
                               "CANCELLED",
                               "ALLOCATION_FAILURE",
                               "CALLBACK_FAILURE",
                               "NUMERIC_RANGE"};
    return status(env, codes.at(static_cast<std::size_t>(value)));
}
jobject searchPhaseValue(JNIEnv& env, rgn::SearchStatus value) {
    constexpr std::array searchPhases{"IN_PROGRESS",
                                      "FOUND",
                                      "NO_PATH",
                                      "WORK_LIMIT",
                                      "MEMORY_LIMIT",
                                      "STATE_LIMIT",
                                      "FRONTIER_LIMIT",
                                      "MISSING_DATA",
                                      "STALE",
                                      "UNSUPPORTED",
                                      "INVALID_SOURCE",
                                      "CANCELLED",
                                      "ALLOCATION_FAILURE",
                                      "CALLBACK_FAILURE",
                                      "NUMERIC_RANGE"};
    return enumValue(env,
                     "rgn/navigation/search/SearchQuery$Phase",
                     searchPhases.at(static_cast<std::size_t>(value)),
                     "Lrgn/navigation/search/SearchQuery$Phase;");
}
jobject searchStatistics(JNIEnv& env, const rgn::SearchStatistics& counters) {
    return construct(env,
                     "rgn/navigation/search/SearchQuery$Statistics",
                     "(JJJJJJJJJJ)V",
                     static_cast<jlong>(counters.work),
                     static_cast<jlong>(counters.sourceCalls),
                     static_cast<jlong>(counters.expansions),
                     static_cast<jlong>(counters.generated),
                     static_cast<jlong>(counters.staleEntries),
                     static_cast<jlong>(counters.states),
                     static_cast<jlong>(counters.queued),
                     static_cast<jlong>(counters.residentBytes),
                     static_cast<jlong>(counters.peakBytes),
                     static_cast<jlong>(counters.controlBytes));
}
jobject searchSnapshot(JNIEnv& env, const rgn::SearchReport& search) {
    return construct(
        env,
        "rgn/internal/jni/navigation/plan/NativePlan$Search",
        "(Lrgn/support/Revision;Lrgn/navigation/search/SearchQuery$Phase;JDLrgn/navigation/search/SearchQuery$Statistics;Z)V",
        movement::revision(env, search.revision),
        searchPhaseValue(env, search.status),
        static_cast<jlong>(search.pathSize),
        search.cost,
        searchStatistics(env, search.statistics),
        jboolean(search.incompleteCoverage));
}
jobject sequenceStatistics(JNIEnv& env, const rgn::MovementSequenceStatistics& sequence) {
    return construct(env,
                     "rgn/internal/jni/navigation/plan/NativePlan$SequenceStatistics",
                     "(JJJJJJ)V",
                     static_cast<jlong>(sequence.work),
                     static_cast<jlong>(sequence.preparedPhases),
                     static_cast<jlong>(sequence.peakScratchBytes),
                     static_cast<jlong>(sequence.residentBytes),
                     static_cast<jlong>(sequence.peakRetainedBytes),
                     static_cast<jlong>(sequence.controlBytes));
}
jobject partialRouteValue(JNIEnv& env, const std::optional<rgn::NavigationPartialRoute>& value) {
    const auto partial =
        value ? construct(env,
                          "rgn/navigation/NavigationPlan$PartialRoute",
                          "(Lrgn/movement/State;Lrgn/movement/State;Lrgn/support/Status;D)V",
                          movement::state(env, value->originalGoal),
                          movement::state(env, value->stop),
                          searchStatusValue(env, value->cause),
                          value->routeCost)
              : nullptr;
    return optional(env, partial);
}
jobject snapshot(JNIEnv& env, const rgn::NavigationReport& value) {
    constexpr std::array phases{"PLANNING", "READY", "FAILED", "CANCELLED"};
    const auto searchValue = searchSnapshot(env, value.search);
    const auto sequenceValue = sequenceStatistics(env, value.sequence);
    return construct(
        env,
        "rgn/internal/jni/navigation/plan/NativePlan$Snapshot",
        "(Lrgn/internal/jni/navigation/plan/NativePlan$Phase;Lrgn/internal/jni/navigation/plan/NativePlan$Search;Lrgn/internal/jni/navigation/plan/NativePlan$SequenceStatistics;JJJJJJLjava/util/Optional;)V",
        enumValue(env,
                  "rgn/internal/jni/navigation/plan/NativePlan$Phase",
                  phases.at(static_cast<std::size_t>(value.phase)),
                  "Lrgn/internal/jni/navigation/plan/NativePlan$Phase;"),
        searchValue,
        sequenceValue,
        static_cast<jlong>(value.peakPathBytes),
        static_cast<jlong>(value.peakAssemblyBytes),
        static_cast<jlong>(value.sourceResidentBytes),
        static_cast<jlong>(value.sourcePeakBytes),
        static_cast<jlong>(value.sourceControlBytes),
        static_cast<jlong>(value.controlBytes),
        partialRouteValue(env, value.partialRoute));
}
jobject preparedSequence(JNIEnv& env, const rgn::MovementSequence* value) {
    if (!value)
        return optional(env, nullptr);
    const auto& input = value->request();
    return optional(
        env,
        construct(
            env,
            "rgn/internal/jni/navigation/plan/NativePlan$Sequence",
            "(Lrgn/support/Revision;Lrgn/support/Revision;Ljava/util/Optional;Lrgn/movement/State;Lrgn/movement/State;JJDD)V",
            movement::revision(env, value->revision()),
            movement::revision(env, value->sourceRevision()),
            optional(env,
                     value->queryRevision() ? movement::revision(env, *value->queryRevision())
                                            : nullptr),
            movement::state(env, input.initial),
            movement::state(env, input.terminal),
            std::bit_cast<jlong>(input.body.value),
            static_cast<jlong>(value->phases().size()),
            value->duration(),
            value->cost()));
}
jobject preparedPhase(JNIEnv& env, const rgn::MovementSequence* sequence, std::size_t position) {
    if (!sequence || position >= sequence->phases().size())
        return optional(env, nullptr);
    const auto& value = sequence->phases()[position];
    return optional(env,
                    construct(env,
                              "rgn/internal/jni/navigation/plan/NativePlan$PreparedPhase",
                              "(Lrgn/movement/MovementModel$Candidate;DD)V",
                              movement::candidate(env, value.candidate),
                              value.begin,
                              value.end));
}
jobject compositionStatistics(JNIEnv& env,
                              const rgn::NavigationSourceCompositionStatistics& value) {
    return construct(env,
                     "rgn/navigation/context/NavigationSourceComposition$Statistics",
                     "(JJJJJJ)V",
                     static_cast<jlong>(value.work),
                     static_cast<jlong>(value.ports),
                     static_cast<jlong>(value.transfers),
                     static_cast<jlong>(value.retainedBytes),
                     static_cast<jlong>(value.peakRetainedBytes),
                     static_cast<jlong>(value.peakScratchBytes));
}

}
