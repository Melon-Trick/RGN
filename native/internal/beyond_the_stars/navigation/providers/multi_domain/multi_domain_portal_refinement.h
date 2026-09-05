#pragma once

#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_route_search.h>

namespace beyond_the_stars::multi_domain_detail {

/// Tightens consecutive continuous apertures in XY, then re-queries every affected provider.
/// Point/action transitions remain fixed anchors. Each run is committed only if complete paths
/// reach the selected crossings and neither total length nor cost increases. Invalid candidates
/// leave the original route intact; cancellation/deadline abort the query instead of being hidden.
///
/// The funnel proposes crossings, not a certified polygon corridor: provider queries certify the
/// result. This improves a selected provider route, but does not prove globally shortest paths or
/// alter high-level route selection. Storage is O(P + output); the restart funnel is O(P^2) worst
/// case, followed by at most P+1 provider queries per run. Existing query budgets/deadlines apply.
void refinePortalRoute(const MultiDomainGraph& graph,
                       const QueryOptions& options,
                       DomainRouteSearchResult& search);

} // namespace beyond_the_stars::multi_domain_detail
