// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../../movement/values.h"
#include <rgn/motion/avoidance.h>
#include <array>
#include <bit>

namespace rgn_java::jni::navigation::execution {
namespace {
constexpr std::array phases{"READY",
                            "ACTIVE",
                            "AWAITING_RECEIPT",
                            "NEEDS_INTERRUPTION",
                            "COMPLETED",
                            "INTERRUPTED",
                            "FAILED"};
constexpr std::array authorities{"FREE", "OWNED", "UNKNOWN"};
constexpr std::array issues{"NONE",
                            "INVALID_SETTINGS",
                            "INVALID_INPUT",
                            "STALE_OBSERVATION",
                            "DEVIATION",
                            "OWNERSHIP",
                            "OUTCOME_UNKNOWN",
                            "INVALID_RECEIPT",
                            "MOVEMENT_FAILURE",
                            "DECLINED"};
constexpr std::array events{"NONE",
                            "COMMAND_READY",
                            "AWAITING_RECEIPT",
                            "BEGAN",
                            "ADVANCED",
                            "COMPLETED",
                            "INTERRUPTION_REQUESTED",
                            "INTERRUPTED",
                            "DECLINED",
                            "FAILED",
                            "IGNORED"};
constexpr std::array kinds{"BEGIN", "ADVANCE", "INTERRUPT", "TRANSITION", "RETARGET"};
constexpr std::array dispositions{"APPLIED", "DECLINED", "UNKNOWN"};
template <class Enum, std::size_t N>
Enum readEnum(JNIEnv& env,
              jobject value,
              const char* type,
              const char* signature,
              const std::array<const char*, N>& names) {
    for (std::size_t index = 0; index < names.size(); ++index)
        if (enumMatches(env, value, type, names[index], signature))
            return static_cast<Enum>(index);
    throw std::invalid_argument("Unknown execution enum");
}
std::optional<rgn::SourceRevision> readRevision(JNIEnv& env, Record& input, const char* field) {
    const auto value = optionalValue(env, input.object(field, "Ljava/util/Optional;"));
    if (!value)
        return {};
    const auto type = checked(env, env.FindClass("rgn/support/Revision"));
    requireInstance(env, value, type);
    return movement::readRevision(env, value);
}
jobject revision(JNIEnv& env, std::optional<rgn::SourceRevision> value) {
    return optional(env, value ? movement::revision(env, *value) : nullptr);
}
jobject policy(JNIEnv& env, const rgn::MovementPhasePolicyReport& value) {
    return construct(env,
                     "rgn/internal/jni/navigation/execution/NativeExecution$Policy",
                     "(Lrgn/support/Revision;JLrgn/movement/MovementStatus;ZJJ)V",
                     movement::revision(env, value.revision),
                     static_cast<jlong>(value.phase),
                     movement::movementStatus(env, value.status),
                     static_cast<jboolean>(value.targetChanged),
                     static_cast<jlong>(value.work),
                     static_cast<jlong>(value.peakBytes));
}
jobject recovery(JNIEnv& env, const rgn::ExecutionRecoveryReport& value) {
    constexpr std::array actions{"REJOIN_PATH", "STOP", "STOP_THEN_REPLAN", "WAIT_FOR_OBSERVATION"};
    return construct(env,
                     "rgn/navigation/execution/NavigationRecovery$Report",
                     "(Lrgn/navigation/execution/NavigationRecovery$Action;Z)V",
                     enumValue(env,
                               "rgn/navigation/execution/NavigationRecovery$Action",
                               actions.at(static_cast<std::size_t>(value.action)),
                               "Lrgn/navigation/execution/NavigationRecovery$Action;"),
                     static_cast<jboolean>(value.stopObserved));
}
}
rgn::MovementPhasePermit readPhasePermitHeader(JNIEnv& env, Record& input) {
    // The fixed header costs O(1) reads and stack, regardless of the peer
    // count. Callers that validate peer geometry attach their own bounded span.
    return {movement::readRevision(env, input.object("revision", "Lrgn/support/Revision;")),
            movement::readRevision(env, input.object("population", "Lrgn/support/Revision;")),
            movement::readRevision(env, input.object("frame", "Lrgn/support/Revision;")),
            {std::bit_cast<std::uint64_t>(input.wide("body"))},
            std::bit_cast<std::uint64_t>(input.wide("observationVersion")),
            input.number("sampledAt"),
            input.number("duration"),
            {}};
}

rgn::ExecutionEvent readEvent(JNIEnv& env, jobject value) {
    return readEnum<rgn::ExecutionEvent>(env,
                                         value,
                                         "rgn/navigation/execution/MovementExecution$Event",
                                         "Lrgn/navigation/execution/MovementExecution$Event;",
                                         events);
}
rgn::MovementCommandKind readKind(JNIEnv& env, jobject value) {
    return readEnum<rgn::MovementCommandKind>(
        env,
        value,
        "rgn/navigation/execution/MovementExecution$CommandKind",
        "Lrgn/navigation/execution/MovementExecution$CommandKind;",
        kinds);
}
rgn::ExecutionReceipt readReceipt(JNIEnv& env, jobject value) {
    Record input(env, value);
    const auto observed = optionalValue(env, input.object("observation", "Ljava/util/Optional;"));
    std::optional<rgn::MovementObservation> observation;
    if (observed) {
        const auto type = checked(env, env.FindClass("rgn/movement/Observation"));
        requireInstance(env, observed, type);
        observation = movement::readObservation(env, observed);
    }
    return {
        movement::readRevision(env, input.object("execution", "Lrgn/support/Revision;")),
        std::bit_cast<std::uint64_t>(input.wide("sequence")),
        readEnum<rgn::ExecutionReceiptStatus>(
            env,
            input.object("disposition", "Lrgn/navigation/execution/MovementExecution$Disposition;"),
            "rgn/navigation/execution/MovementExecution$Disposition",
            "Lrgn/navigation/execution/MovementExecution$Disposition;",
            dispositions),
        {readEnum<rgn::ExecutionIssue>(
             env,
             input.object("issue", "Lrgn/navigation/execution/MovementExecution$Issue;"),
             "rgn/navigation/execution/MovementExecution$Issue",
             "Lrgn/navigation/execution/MovementExecution$Issue;",
             issues),
         movement::movementStatus(env, input.object("detail", "Lrgn/movement/MovementStatus;")),
         movement::readRefusal(env, input.object("refusal", "Lrgn/movement/MovementRefusal;"))},
        observation,
        readRevision(env, input, "coordination"),
        readRevision(env, input, "regionalRevision"),
        readRevision(env, input, "regionalContinuation"),
        readRevision(env, input, "steeringBoundary")};
}
jobject eventValue(JNIEnv& env, rgn::ExecutionEvent event) {
    return enumValue(env,
                     "rgn/navigation/execution/MovementExecution$Event",
                     events.at(static_cast<std::size_t>(event)),
                     "Lrgn/navigation/execution/MovementExecution$Event;");
}
jobject snapshot(JNIEnv& env, const View& owner, const rgn::ExecutionUpdate& update) {
    const auto& value = update.report;
    const auto& arrival = owner.arrival;
    const auto* pending = owner.pending;
    return construct(
        env,
        "rgn/internal/jni/navigation/execution/NativeExecution$Snapshot",
        "(Lrgn/navigation/execution/MovementExecution$Event;Lrgn/navigation/execution/MovementExecution$Phase;Lrgn/navigation/execution/MovementExecution$Authority;Lrgn/navigation/execution/MovementExecution$Issue;Lrgn/movement/MovementStatus;Lrgn/movement/MovementRefusal;DZJJJDJLjava/util/Optional;ZLjava/util/Optional;Ljava/util/Optional;Ljava/util/OptionalLong;)V",
        eventValue(env, update.event),
        enumValue(env,
                  "rgn/navigation/execution/MovementExecution$Phase",
                  phases.at(static_cast<std::size_t>(value.phase)),
                  "Lrgn/navigation/execution/MovementExecution$Phase;"),
        enumValue(env,
                  "rgn/navigation/execution/MovementExecution$Authority",
                  authorities.at(static_cast<std::size_t>(value.authority)),
                  "Lrgn/navigation/execution/MovementExecution$Authority;"),
        enumValue(env,
                  "rgn/navigation/execution/MovementExecution$Issue",
                  issues.at(static_cast<std::size_t>(value.problem.issue)),
                  "Lrgn/navigation/execution/MovementExecution$Issue;"),
        movement::movementStatus(env, value.problem.movement),
        movement::refusal(env, value.problem.refusal),
        value.elapsed,
        static_cast<jboolean>(value.interruptionRequested),
        static_cast<jlong>(value.work),
        static_cast<jlong>(value.peakSamplingBytes),
        static_cast<jlong>(value.movementIndex),
        value.movementElapsed,
        static_cast<jlong>(value.peakPreparationBytes),
        optional(env, value.policy ? policy(env, *value.policy) : nullptr),
        static_cast<jboolean>(value.recoveryNeeded),
        optional(env, value.recovery ? recovery(env, *value.recovery) : nullptr),
        optional(env, arrival ? movement::observation(env, *arrival) : nullptr),
        movement::optionalLong(env, pending ? std::optional{pending->sequence()} : std::nullopt));
}
jobject command(JNIEnv& env, const rgn::MovementCommand& value) {
    return construct(
        env,
        "rgn/internal/jni/navigation/execution/NativeExecution$Command",
        "(Lrgn/support/Revision;JLrgn/navigation/execution/MovementExecution$CommandKind;Lrgn/movement/Observation;Lrgn/movement/MovementModel$Candidate;DDZZLjava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;)V",
        movement::revision(env, value.execution()),
        std::bit_cast<jlong>(value.sequence()),
        enumValue(env,
                  "rgn/navigation/execution/MovementExecution$CommandKind",
                  kinds.at(static_cast<std::size_t>(value.kind())),
                  "Lrgn/navigation/execution/MovementExecution$CommandKind;"),
        movement::observation(env, value.before()),
        movement::candidate(env, value.candidate()),
        value.begin(),
        value.end(),
        static_cast<jboolean>(value.phaseFinal()),
        static_cast<jboolean>(value.releasesAtPhaseEnd()),
        revision(env, value.regionalRevision()),
        revision(env, value.regionalContinuation()),
        revision(env, value.coordination()),
        revision(env, value.steeringBoundary()));
}
jobject result(JNIEnv& env,
               const View& owner,
               const std::optional<rgn::ExecutionUpdate>& update,
               const rgn::MovementCommand* pending,
               bool acknowledgeCause) {
    reserveLocals(env);
    const auto facts = update ? snapshot(env, owner, *update) : nullptr;
    const auto value = pending ? command(env, *pending) : nullptr;
    const auto output = construct(env,
                                  "rgn/internal/jni/navigation/execution/NativeExecution$Result",
                                  "(Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;)V",
                                  optional(env, facts),
                                  optional(env, value),
                                  optional(env, Call::current()->cause()));
    if (acknowledgeCause)
        Call::current()->resultOwnsCause(Call::current()->cause());
    return output;
}
jobject admission(JNIEnv& env,
                  const View& owner,
                  const rgn::NavigationAdmission& value,
                  std::uint64_t work,
                  std::size_t controlBytes,
                  bool acknowledgeCause) {
    reserveLocals(env);
    constexpr std::array phases{"READY", "NOT_READY", "AUTHORITY_UNRESOLVED", "REFUSED"};
    const auto& native = owner.report;
    const auto facts =
        native ? snapshot(env, owner, {rgn::ExecutionEvent::none, *native}) : nullptr;
    auto code = value.status == rgn::NavigationAdmissionStatus::ready ? status(env, "READY")
                : value.status == rgn::NavigationAdmissionStatus::authorityUnresolved
                    ? status(env, "AUTHORITY_UNRESOLVED")
                : value.problem.issue == rgn::NavigationIssue::none
                    ? status(env, "REFUSED")
                    : statusValue(env, value.problem);
    if (Call::current()->failed())
        code = status(env, "CALLBACK_FAILURE");
    const auto output = construct(
        env,
        "rgn/internal/jni/navigation/execution/NativeExecution$Admission",
        "(Lrgn/support/Status;Lrgn/internal/jni/navigation/execution/NativeExecution$AdmissionDisposition;ZLrgn/internal/jni/navigation/NavigationValues$Problem;JJLjava/util/Optional;Ljava/util/Optional;)V",
        code,
        enumValue(env,
                  "rgn/internal/jni/navigation/execution/NativeExecution$AdmissionDisposition",
                  phases.at(static_cast<std::size_t>(value.status)),
                  "Lrgn/internal/jni/navigation/execution/NativeExecution$AdmissionDisposition;"),
        static_cast<jboolean>(value.committed),
        problem(env, value.problem),
        static_cast<jlong>(work),
        static_cast<jlong>(controlBytes),
        optional(env, facts),
        optional(env, Call::current()->cause()));
    if (acknowledgeCause)
        Call::current()->resultOwnsCause(Call::current()->cause());
    return output;
}
std::optional<rgn::ExecutionUpdate> current(const View& owner) {
    return owner.report
               ? std::optional{rgn::ExecutionUpdate{rgn::ExecutionEvent::none, *owner.report}}
               : std::nullopt;
}

}
