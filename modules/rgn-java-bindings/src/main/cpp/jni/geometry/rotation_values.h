// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/world/rigid_rotation.h>

namespace rgn_java::jni::geometry {
std::optional<rgn::RigidRotation> readRotation(JNIEnv&, jobject);
}
