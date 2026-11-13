// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "volume.h"

namespace rgn_java::jni::volume {
rgn::VolumeStatus externalHealth(const rgn::Volume&) noexcept;
void requireHealthy(JNIEnv&, const VolumePeer&);
}
