// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../values.h"
#include <rgn/motion/steering_guard.h>
namespace rgn_java::jni::steering {
rgn::SteeringCondition readCondition(JNIEnv&, jobject);
void appendGuardNodes(JNIEnv&,
                      jobject,
                      std::size_t maximumNodes,
                      std::pmr::vector<rgn::SteeringGuardNode>&);
void readGuard(JNIEnv&,
               jobject,
               rgn::SteeringGuardBuilder&,
               const rgn::SteeringGuardLimits&,
               std::size_t& nodeCount,
               rgn::WorkBudget&,
               std::pmr::memory_resource&);
}
