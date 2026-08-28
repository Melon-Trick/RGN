#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>

namespace beyond_the_stars::post_processing_detail {

class PathOptimizationStages final {
public:
    static void shortcut(
        Path& path, const Volume& volume, const QueryOptions& options);

    static void smooth(
        Path& path, const Volume& volume, const QueryOptions& options);
};

} // namespace beyond_the_stars::post_processing_detail
