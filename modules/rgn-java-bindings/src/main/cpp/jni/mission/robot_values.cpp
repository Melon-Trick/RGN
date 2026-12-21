// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "robot_values.h"
#include "../support/optional_double.h"
#include "action_values.h"
#include "values.h"
#include "../movement/values.h"
#include "../navigation/execution/values.h"
#include "../navigation/values.h"

namespace rgn_java::jni::mission {
namespace {
jobject preparation(JNIEnv& env, const rgn::MovementSequenceStatistics& value) {
    return construct(env,
                     "rgn/mission/Robot$Preparation",
                     "(JJJJJJ)V",
                     static_cast<jlong>(value.work),
                     static_cast<jlong>(value.preparedPhases),
                     static_cast<jlong>(value.peakScratchBytes),
                     static_cast<jlong>(value.residentBytes),
                     static_cast<jlong>(value.peakRetainedBytes),
                     static_cast<jlong>(value.controlBytes));
}
jobject planningMemory(JNIEnv& env, const rgn::NavigationSessionReport& value) {
    return construct(env,
                     "rgn/mission/Robot$PlanningMemory",
                     "(JJJJJJJJ)V",
                     static_cast<jlong>(value.peakPathBytes),
                     static_cast<jlong>(value.peakAssemblyBytes),
                     static_cast<jlong>(value.sourceResidentBytes),
                     static_cast<jlong>(value.sourcePeakBytes),
                     static_cast<jlong>(value.sourceControlBytes),
                     static_cast<jlong>(value.graphControlBytes),
                     static_cast<jlong>(value.controlBytes),
                     static_cast<jlong>(value.peakUpdateBytes));
}
jobject planning(JNIEnv& env, const rgn::NavigationSessionReport& value) {
    const auto revisions =
        construct(env,
                  "rgn/mission/RobotHost$Revisions",
                  "(Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;)V",
                  movement::revision(env, value.source),
                  movement::revision(env, value.search.graph),
                  movement::revision(env, value.search.search.revision));
    return construct(
        env,
        "rgn/mission/Robot$Planning",
        "(Lrgn/support/Status;Lrgn/mission/RobotHost$Revisions;JJJJJLrgn/mission/Robot$Preparation;Lrgn/mission/Robot$PlanningMemory;Ljava/util/Optional;Ljava/util/OptionalLong;Ljava/util/OptionalDouble;)V",
        navigation::sessionStatus(env, value),
        revisions,
        std::bit_cast<jlong>(value.initial.value),
        std::bit_cast<jlong>(value.terminal.value),
        std::bit_cast<jlong>(value.search.episode),
        static_cast<jlong>(value.search.totalWork),
        static_cast<jlong>(value.planningWork),
        preparation(env, value.sequence),
        planningMemory(env, value),
        optional(env,
                 value.sourceComposition
                     ? navigation::compositionStatistics(env, *value.sourceComposition)
                     : nullptr),
        movement::optionalLong(env, value.canonicalStateCount),
        optionalDouble(env, value.stopConnectorCost));
}
}

jobject robotActionPoll(JNIEnv& env, const rgn::RobotActionPoll& value) {
    auto& call = *Call::current();
    const auto cause = call.cause();
    const auto poll = construct(
        env,
        "rgn/mission/Robot$ActionPoll",
        "(Lrgn/mission/MissionStatus;Lrgn/mission/MissionAction$Phase;Lrgn/mission/MissionAction$Wait;Ljava/util/Optional;Lrgn/support/Status;Ljava/util/Optional;)V",
        status(env, value.status),
        actionPhase(env, value.phase),
        actionWait(env, value.wait),
        optional(env, value.order ? actionOrder(env, *value.order) : nullptr),
        navigation::statusValue(env, value.navigation),
        optional(env, cause));
    call.resultOwnsCause(cause);
    return poll;
}

jobject robotNavigationValue(JNIEnv& env,
                             const navigation::execution::View& execution,
                             const rgn::RobotNavigationStatus& value) {
    navigation::reserveLocals(env);
    const auto report = value.execution
                            ? navigation::execution::snapshot(
                                  env, execution, {rgn::ExecutionEvent::none, *value.execution})
                            : nullptr;
    const auto& regional = value.regional;
    const auto progress = regional ? construct(env,
                                               "rgn/mission/RobotRegional$Progress",
                                               "(Lrgn/support/Status;JJJJJZ)V",
                                               navigation::statusValue(env, regional->problem),
                                               static_cast<jlong>(regional->confirmedTransfers),
                                               static_cast<jlong>(regional->residentBytes),
                                               static_cast<jlong>(regional->planningWork),
                                               static_cast<jlong>(regional->executionWork),
                                               static_cast<jlong>(regional->restarts),
                                               static_cast<jboolean>(regional->restarting))
                                   : nullptr;
    return construct(
        env,
        "rgn/internal/jni/mission/NativeRobot$NavigationValue",
        "(Lrgn/mission/MissionAction$Ticket;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;ZZLjava/util/Optional;Ljava/util/Optional;)V",
        actionTicket(env, value.ticket),
        optional(env, value.planning ? planning(env, *value.planning) : nullptr),
        optional(env, report),
        optional(env,
                 value.configuration ? movement::revision(env, *value.configuration) : nullptr),
        static_cast<jboolean>(value.stopping),
        static_cast<jboolean>(value.awaitingMissionReceipt),
        optional(env, progress),
        optional(env, value.frame ? navigation::frameValue(env, *value.frame) : nullptr));
}

jobject robotMovementValue(JNIEnv& env,
                           const navigation::execution::View& execution,
                           rgn::DecisionStatus value,
                           std::optional<rgn::ExecutionUpdate> update,
                           const rgn::MovementCommand* command) {
    auto& call = *Call::current();
    const auto cause = call.cause();
    const auto outcome = construct(
        env,
        "rgn/internal/jni/mission/NativeRobot$MovementValue",
        "(Lrgn/mission/MissionStatus;Lrgn/internal/jni/navigation/execution/NativeExecution$Result;)V",
        status(env, value),
        navigation::execution::result(env, execution, update, command, false));
    call.resultOwnsCause(cause);
    return outcome;
}
}
