// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../values.h"
#include "../../support/objects.h"
#include <rgn/world/ground.h>

namespace rgn_java::jni::ground {
struct RasterFacts {
    rgn::GroundBuildStatus status;
    rgn::GroundBuildStatistics statistics;
};
struct ImportFacts {
    rgn::GroundImportStatus status;
    rgn::GroundImportIssue issue;
    std::optional<std::size_t> element;
    rgn::GroundImportStatistics statistics;
};
struct MeshPeer {
    std::shared_ptr<const rgn::GroundMesh> value;
    std::optional<RasterFacts> raster;
    std::optional<ImportFacts> imported;
};
rgn::GroundUpAxis up(JNIEnv&, jobject);
jobject up(JNIEnv&, rgn::GroundUpAxis);
rgn::GroundSettings settings(Record&);
rgn::GroundSettings settings(JNIEnv&, jobject);
jobject settings(JNIEnv&, const rgn::GroundSettings&);
jobject metadata(JNIEnv&, const rgn::GroundMesh&);
jobject raster(JNIEnv&, const std::optional<RasterFacts>&);
jobject imported(JNIEnv&, const std::optional<ImportFacts>&);
const char* statusName(rgn::GroundBuildStatus);
const char* statusName(rgn::GroundImportStatus);
jobject polygon(JNIEnv&, const rgn::GroundPolygon&);
jobject corner(JNIEnv&, const rgn::GroundCorner&);
}
