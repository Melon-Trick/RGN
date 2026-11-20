// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/mission/action.h>

namespace rgn_java::jni::mission {
rgn::MissionActionScope readActionScope(JNIEnv&, jobject);
rgn::MissionActionRunLimits readActionRunLimits(JNIEnv&, jobject);
rgn::MissionActionReceipt readActionReceipt(JNIEnv&, jobject);
jobject actionPhase(JNIEnv&, rgn::MissionActionPhase);
jobject actionWait(JNIEnv&, rgn::MissionActionWait);
jobject actionTicket(JNIEnv&, rgn::MissionActionTicket);
jobject actionOrder(JNIEnv&, const rgn::MissionActionOrder&);
jobject actionPoll(JNIEnv&, const rgn::MissionActionPoll&);
}
