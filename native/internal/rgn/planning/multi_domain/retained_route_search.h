#pragma once

#include <rgn/planning/incremental/navigation_domain_routes.h>
#include <rgn/planning/multi_domain/multi_domain_route_search.h>

namespace rgn::multi_domain_detail {
struct RetainedRouteAccess {
    static DomainRouteSearchResult find(NavigationDomainRoutes& retained,
                                        std::shared_ptr<const MultiDomainGraph> graph,
                                        Vec3 start,
                                        Vec3 goal,
                                        const QueryOptions& requested,
                                        const MultiDomainSettings& settings,
                                        foundation_detail::BudgetMemoryResource* memory);
};
} // namespace rgn::multi_domain_detail
