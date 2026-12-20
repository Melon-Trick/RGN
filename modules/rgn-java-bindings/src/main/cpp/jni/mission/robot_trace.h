// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/robot_trace.h>
#include <jni.h>
#include <vector>

namespace rgn_java::jni::mission {
struct StandardRobot;
// One allocation for the recording, one reusable event scratch area.
// The writer borrows the backing storage. Neither buffer grows during a tick.
struct JourneyRecording {
    JourneyRecording(std::size_t capacity, std::size_t eventBytes, const rgn::RobotTraceScenario&);
    std::span<const std::byte> events(JNIEnv&, jbyteArray);
    std::vector<std::byte> storage, scratch;
    rgn::RobotTraceWriter writer;
};
jobject replayJourney(JNIEnv&, StandardRobot*, rgn::DecisionStatus, jlong, jobject);
}
