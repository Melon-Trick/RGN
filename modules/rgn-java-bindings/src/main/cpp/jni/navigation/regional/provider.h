// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/navigation/configuration.h>
#include <rgn/planning/regional_movement.h>

namespace rgn_java::jni::navigation::regional {
// Retain the same adapter used by one-shot refinement under the Robot transport cap.
std::shared_ptr<rgn::RegionalMovementProvider> captureProvider(JNIEnv&,
                                                               jobject,
                                                               const rgn::NavigationConfiguration&,
                                                               rgn::MovementBody,
                                                               const rgn::MovementWorld&,
                                                               std::size_t,
                                                               std::size_t,
                                                               std::pmr::memory_resource&);
}
