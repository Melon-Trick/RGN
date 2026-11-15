// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search.h>
#include <rgn/support/source_revision.h>

namespace rgn_java::jni::navigation {
struct MixedCrossing {
    rgn::SearchState from, target;
};
struct MixedPorts {
    rgn::SourceRevision source;
    MixedCrossing departure, arrival;
};
}
