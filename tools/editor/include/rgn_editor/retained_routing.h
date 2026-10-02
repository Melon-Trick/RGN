#pragma once
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/planning/incremental/navigation_provider_routes.h>

#include <memory>
#include <vector>

namespace rgn_editor {
/// A shared destination/profile within one runner world. The native service owns all search.
struct RetainedActorRouting {
    rgn::NavigationIncrementalSettings settings;
    bool flow{};
    rgn::Vec3 goal;
    rgn::QueryPathPolicy policy;
    rgn::QueryPolicySet custom;
    std::shared_ptr<const rgn::INavigationProvider> provider;
    std::shared_ptr<rgn::NavigationProviderRoutes> routes;
    std::shared_ptr<const rgn::NavigationFlowField> field;
};
/// Lightweight handoff; search state is copied on the worker before rebinding the terrain.
using RunnerRoutingCache = std::vector<std::shared_ptr<const RetainedActorRouting>>;
} // namespace rgn_editor
