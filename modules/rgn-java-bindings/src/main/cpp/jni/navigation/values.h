// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/objects.h"
#include <rgn/navigation/navigation.h>
#include <optional>

namespace rgn_java::jni::navigation {
std::size_t size(jlong);
void reserveLocals(JNIEnv&);
jobject frameValue(JNIEnv&, const rgn::NavigationFrameReport&);
jobject frameResult(JNIEnv&, jobject report, const rgn::NavigationFrameReport&);
rgn::SearchSourceStatus readAvailability(JNIEnv&, jobject);
jobject problem(JNIEnv&, const rgn::NavigationProblem&);
jobject statusValue(JNIEnv&, const rgn::NavigationProblem&);
jobject statusValue(JNIEnv&, const rgn::NavigationReport&);
jobject sessionStatus(JNIEnv&, const rgn::NavigationSessionReport&);
jobject partialRouteValue(JNIEnv&, const std::optional<rgn::NavigationPartialRoute>&);
jobject snapshot(JNIEnv&, const rgn::NavigationReport&);
jobject searchSnapshot(JNIEnv&, const rgn::SearchReport&);
jobject searchStatusValue(JNIEnv&, rgn::SearchStatus);
jobject searchPhaseValue(JNIEnv&, rgn::SearchStatus);
jobject searchStatistics(JNIEnv&, const rgn::SearchStatistics&);
jobject sequenceStatistics(JNIEnv&, const rgn::MovementSequenceStatistics&);
jobject preparedSequence(JNIEnv&, const rgn::MovementSequence*);
jobject preparedPhase(JNIEnv&, const rgn::MovementSequence*, std::size_t);
jobject compositionStatistics(JNIEnv&, const rgn::NavigationSourceCompositionStatistics&);

}
