#pragma once
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_routes.h>

#include <memory>

namespace bts_editor {
/// A shared destination/profile within one runner world. The native service owns all search.
struct RetainedActorRouting {
    beyond_the_stars::NavigationIncrementalSettings settings;
    bool flow{};
    beyond_the_stars::Vec3 goal;
    beyond_the_stars::QueryPathPolicy policy;
    beyond_the_stars::QueryPolicySet custom;
    std::shared_ptr<const beyond_the_stars::INavigationProvider> provider;
    std::shared_ptr<beyond_the_stars::NavigationProviderRoutes> routes;
};
} // namespace bts_editor
