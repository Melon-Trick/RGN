// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/movement/movement_builder.h>
#include <memory_resource>

namespace rgn_java::jni::movement {
// Real kernel substitutions. Their owned global refs follow the immutable
// native capture, never a Java peer/root list. Allocation uses caller memory;
// host/VM storage and the quota controller remain separately owned.
std::shared_ptr<const rgn::MovementPoseSampler>
makePoseSampler(JNIEnv&, jobject callback, const std::shared_ptr<std::pmr::memory_resource>&);
std::shared_ptr<const rgn::MovementModel>
makeHostModel(JNIEnv&,
              rgn::SourceRevision,
              bool passive,
              jobject callback,
              jobject capabilities,
              const std::shared_ptr<std::pmr::memory_resource>&);
}
