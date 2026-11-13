// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "volume.h"
#include "../../support/objects.h"

namespace rgn_java::jni::volume {
using Kind = rgn::VolumeStatus;
std::size_t size(jlong);
const char* statusName(Kind);
jobject detail(JNIEnv&, Kind);
Kind readDetail(JNIEnv&, jobject);
jobject region(JNIEnv&, rgn::VolumeRegion);
rgn::VolumeRegion readRegion(JNIEnv&, jobject);
Kind callbackStatus(JNIEnv&, jobject);
jobject statistics(JNIEnv&, const rgn::VolumeBuildStatistics&);
jobject cell(JNIEnv&, const rgn::VolumeCell&, rgn::SourceRevision);
jobject
info(JNIEnv&, const rgn::Volume&, bool external = false, std::size_t declaredExternalBytes = 0);
}
