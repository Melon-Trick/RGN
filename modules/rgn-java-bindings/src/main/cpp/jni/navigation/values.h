// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/objects.h"
#include <rgn/navigation/navigation.h>

namespace rgn_java::jni::navigation {
std::size_t size(jlong);
void reserveLocals(JNIEnv&);
rgn::SearchSourceStatus readAvailability(JNIEnv&, jobject);
jobject problem(JNIEnv&, const rgn::NavigationProblem&);
jobject statusValue(JNIEnv&, const rgn::NavigationProblem&);
jobject statusValue(JNIEnv&, const rgn::NavigationReport&);
jobject snapshot(JNIEnv&, const rgn::NavigationReport&);
}
