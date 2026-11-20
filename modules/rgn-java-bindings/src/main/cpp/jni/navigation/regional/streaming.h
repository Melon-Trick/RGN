// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/planning/regional_geometry_cache.h>

namespace rgn_java::jni::navigation::regional {
rgn::RegionalGeometryAcquisition lookupStreamingGeometry(JNIEnv&,
                                                         jobject owner,
                                                         jobject key,
                                                         rgn::SourceRevision requested,
                                                         rgn::SourceRevision world,
                                                         rgn::NavigationSourceDomain,
                                                         rgn::WorkBudget&);
}
