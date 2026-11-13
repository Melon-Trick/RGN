// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../session/session.h"

namespace rgn_java::jni::navigation::execution {
rgn::ExecutionReceipt readReceipt(JNIEnv&, jobject);
jobject snapshot(JNIEnv&, const SessionPeer&, const rgn::ExecutionUpdate&);
jobject command(JNIEnv&, const rgn::MovementCommand&);
jobject result(JNIEnv&,
               const SessionPeer&,
               const std::optional<rgn::ExecutionUpdate>&,
               const rgn::MovementCommand* = nullptr);
jobject admission(JNIEnv&,
                  const SessionPeer&,
                  const rgn::NavigationAdmission&,
                  std::uint64_t,
                  bool acknowledgeCause = true);
}
