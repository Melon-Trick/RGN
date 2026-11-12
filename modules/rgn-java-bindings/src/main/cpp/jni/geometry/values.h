// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/world/geometry.h>
namespace rgn_java::jni::geometry {
rgn::Vec3 vector(JNIEnv&, jobject);
jobject vector(JNIEnv&, rgn::Vec3);
std::optional<rgn::Aabb> bounds(JNIEnv&, jobject);
jobject bounds(JNIEnv&, const rgn::Aabb&);
[[noreturn]] void invalid(JNIEnv&);
}
