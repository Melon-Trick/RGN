// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../geometry/values.h"
#include <jni.h>
#include <rgn/movement/movement.h>

namespace rgn_java::jni::movement {
// Per callback owner. The two IDs are published together after both
// lookups succeed. A one-off conversion uses a temporary reader.
struct RevisionFields {
    jfieldID identity{}, revision{};
    rgn::SourceRevision read(JNIEnv&, jobject);
};

struct MetadataFields {
    jfieldID source{}, gravity{};
    RevisionFields revision;
    geometry::VectorFields vector;
};
}
