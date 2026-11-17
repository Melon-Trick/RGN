// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"

namespace rgn_java::jni::navigation {
// Synchronous projection of a plan result. The native peer stays owned until
// both the plan Build and the enclosing Java result have been constructed.
struct PlanProjection {
    const void* context{};
    jobject (*wrap)(JNIEnv&, const void*, jobject){};
};
jobject
publishProjectedPlan(JNIEnv&, rgn::NavigationProblem, std::unique_ptr<PlanPeer>, PlanProjection);
// Reports a refused opening while the caller keeps its existing grant/peer.
jobject publishPlanRefusal(JNIEnv&, rgn::NavigationProblem, const PlanPeer*);
}
