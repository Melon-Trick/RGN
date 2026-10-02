#pragma once
#include <rgn/navigation/surface/surface_graph.h>
#include <rgn/planning/incremental/navigation_provider_graph.h>

namespace rgn::surface_detail {
[[nodiscard]] NavigationProviderGraphCapture
captureSurfaceRoutingGraph(std::shared_ptr<const SurfaceGraph> source,
                           const QueryOptions& options,
                           const NavigationIncrementalSettings& limits);
}
