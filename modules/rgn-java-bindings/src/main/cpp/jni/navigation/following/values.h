// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../execution/values.h"
namespace rgn_java::jni::navigation::following {
jobject report(JNIEnv&,
               const execution::View&,
               const rgn::NavigationAdmission&,
               std::uint64_t work,
               std::size_t conversion,
               std::size_t controls);
}
