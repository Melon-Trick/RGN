// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/planning/ground_movement.h>

namespace rgn_java::jni::navigation {
std::size_t groundSamplerControlBytes() noexcept;
std::shared_ptr<rgn::GroundStateSampler> captureGroundSampler(JNIEnv&, jobject);
}
