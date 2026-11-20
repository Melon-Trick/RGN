// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/mission/state_machine.h>

namespace rgn_java::jni::mission {
std::uint64_t readId(JNIEnv&, jobject);
rgn::MissionValueKind readKind(JNIEnv&, jobject);
rgn::MissionValue readPayload(JNIEnv&, jobject);
std::optional<rgn::MissionValue> readOptionalPayload(JNIEnv&, jobject);
jobject payload(JNIEnv&, const rgn::MissionValue&);
rgn::MissionEvent readEvent(JNIEnv&, jobject);
jobject event(JNIEnv&, const rgn::MissionEvent&);
rgn::MissionFactWrite readWrite(JNIEnv&, jobject);
jobject factReading(JNIEnv&, const rgn::MissionFactReading&);
rgn::MissionInstanceLimits readInstanceLimits(JNIEnv&, jobject);
jobject postStatus(JNIEnv&, rgn::MissionPostStatus);
jobject stepValue(JNIEnv&, const rgn::MissionStep&);
}
