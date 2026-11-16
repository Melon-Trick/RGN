// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/planning/destination_field.h>

namespace rgn_java::jni::navigation::field {
jobject tableStatistics(JNIEnv&,
                        rgn::SearchState destination,
                        rgn::SearchStatus,
                        rgn::SourceRevision,
                        const rgn::DestinationFieldStatistics&,
                        std::size_t ownerBytes);
jobject tableLookup(JNIEnv&, const rgn::DestinationField&, jlong, jobject, jlong, jlong);
}
