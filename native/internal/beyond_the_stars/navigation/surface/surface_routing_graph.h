#pragma once
#include <beyond_the_stars/navigation/surface/surface_graph.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_graph.h>

namespace beyond_the_stars::surface_detail {
[[nodiscard]] NavigationProviderGraphCapture
captureSurfaceRoutingGraph(std::shared_ptr<const SurfaceGraph> source,
                           const QueryOptions& options,
                           const NavigationIncrementalSettings& limits);
}
