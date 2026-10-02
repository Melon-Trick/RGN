#pragma once

#include <rgn/planning/core/navigation_pathing_types.h>

namespace rgn::post_processing_detail {

class PathAnnotationStages final {
public:
    static void buildCorridor(Path& path, const Volume& volume, const QueryOptions& options);

    static void annotateTrajectory(Path& path, const Volume& volume, const QueryOptions& options);
};

} // namespace rgn::post_processing_detail
