#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

namespace beyond_the_stars::post_processing_detail {

class PathAnnotationStages final {
public:
    static void buildCorridor(
        Path& path, const Volume& volume, const QueryOptions& options);

    static void annotateTrajectory(
        Path& path, const Volume& volume, const QueryOptions& options);
};

} // namespace beyond_the_stars::post_processing_detail
