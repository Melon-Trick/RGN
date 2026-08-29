#pragma once

#include <beyond_the_stars/navigation/surface/surface_graph.h>

namespace beyond_the_stars::surface_detail {

class SurfacePathfinder final {
public:
    [[nodiscard]] static PathResult find(
        const SurfaceGraph& graph, Vec3 start, Vec3 goal,
        const QueryOptions& options);
};

} // namespace beyond_the_stars::surface_detail
