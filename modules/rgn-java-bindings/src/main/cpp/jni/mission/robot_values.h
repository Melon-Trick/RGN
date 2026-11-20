// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/mission/robot.h>

namespace rgn_java::jni::mission {
jobject robotActionPoll(JNIEnv&, const rgn::RobotActionPoll&);
jobject robotNavigation(JNIEnv&, const rgn::Robot&, const rgn::RobotNavigationStatus&);
jobject robotMovement(JNIEnv&,
                      const rgn::Robot&,
                      rgn::DecisionStatus,
                      std::optional<rgn::ExecutionUpdate>,
                      const rgn::MovementCommand* = nullptr);
}
