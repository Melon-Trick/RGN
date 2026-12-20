// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../navigation/execution/values.h"
#include <rgn/mission/robot.h>

namespace rgn_java::jni::mission {
jobject robotActionPoll(JNIEnv&, const rgn::RobotActionPoll&);
jobject robotNavigationValue(JNIEnv&,
                             const navigation::execution::View&,
                             const rgn::RobotNavigationStatus&);
jobject robotMovementValue(JNIEnv&,
                           const navigation::execution::View&,
                           rgn::DecisionStatus,
                           std::optional<rgn::ExecutionUpdate>,
                           const rgn::MovementCommand* = nullptr);

template <class Controller>
jobject
robotNavigation(JNIEnv& env, const Controller& robot, const rgn::RobotNavigationStatus& value) {
    return robotNavigationValue(
        env, {value.execution, robot.arrival(), robot.pendingMovement()}, value);
}
template <class Controller>
jobject robotMovement(JNIEnv& env,
                      const Controller& robot,
                      rgn::DecisionStatus status,
                      std::optional<rgn::ExecutionUpdate> update,
                      const rgn::MovementCommand* command = nullptr) {
    return robotMovementValue(env,
                              {update ? std::optional{update->report} : std::nullopt,
                               robot.arrival(),
                               robot.pendingMovement()},
                              status,
                              update,
                              command);
}
}
