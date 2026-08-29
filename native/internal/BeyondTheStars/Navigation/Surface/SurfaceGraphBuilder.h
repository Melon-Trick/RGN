#pragma once

#include <BeyondTheStars/Navigation/Surface/SurfaceGraph.h>

namespace beyond_the_stars::surface_detail {

struct SurfaceGraphBuildOutput {
    SurfaceBuildResult result;
    SurfaceGraph graph;
};

class SurfaceGraphBuilder final {
public:
    [[nodiscard]] static SurfaceGraphBuildOutput build(
        const GeometryProvider& geometry,
        const SurfaceBuildSettings& settings);
};

} // namespace beyond_the_stars::surface_detail
