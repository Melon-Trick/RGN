#pragma once

#include <rgn/navigation/surface/surface_graph.h>

namespace rgn::surface_detail {

struct SurfaceGraphBuildOutput {
    SurfaceBuildResult result;
    SurfaceGraph graph;
};

class SurfaceGraphBuilder final {
public:
    [[nodiscard]] static SurfaceGraphBuildOutput build(const GeometryProvider& geometry,
                                                       const SurfaceBuildSettings& settings);
};

} // namespace rgn::surface_detail
