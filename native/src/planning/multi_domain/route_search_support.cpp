#include <beyond_the_stars/planning/multi_domain/route_search_support.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <utility>

#include "beyond_the_stars/navigation/foundation/memory/budget_allocator.h"
#include "beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_graph.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_planner.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_route_search.h"
#include "beyond_the_stars/planning/multi_domain/provider_query_read_set.h"

namespace beyond_the_stars::multi_domain_detail {
std::optional<PathStatus>
projectEndpoint(const MultiDomainGraph& graph,
                Vec3 point,
                foundation_detail::BudgetVector<EndpointProjection>& projections,
                const QueryOptions& queryOptions,
                const MultiDomainSettings& settings,
                ProviderQueryReadSet& readSet) {
    if (!settings.nearestEndpointProjection)
        return std::nullopt;
    float nearestUpperBound = std::numeric_limits<float>::infinity();
    std::optional<PathStatus> projectionFailure;
    QueryOptions projectionOptions = queryOptions;
    projectionOptions.search.allowPartial = false;
    for (const ProviderEntry& entry : graph.providers()) {
        if (!providerAllowed(entry.provider, settings) || !entry.provider->bounds().contains(point))
            continue;
        if (const auto status = interrupted(queryOptions))
            return status;
        const auto projection =
            readSet.estimate(entry.id, entry.provider, point, point, projectionOptions);
        if (projection.status == PathStatus::cancelled || projection.status == PathStatus::timedOut
            || projection.status == PathStatus::budgetExceeded
            || projection.status == PathStatus::staleVolume)
            return projection.status;
        if (projection.status != PathStatus::success || !projection.endpoint.finite()) {
            if (projection.status == PathStatus::invalidRequest)
                projectionFailure = projection.status;
            continue;
        }
        if (!std::isfinite(projection.endpointProjectionTolerance)
            || projection.endpointProjectionTolerance < 0)
            return PathStatus::invalidRequest;
        const float separation = distance(point, projection.endpoint);
        if (!std::isfinite(separation))
            continue;
        nearestUpperBound =
            std::min(nearestUpperBound, separation + projection.endpointProjectionTolerance);
        projections.push_back({entry.id, separation, projection.endpointProjectionTolerance});
    }
    // Compare uncertainty intervals from BOTH independent rasterizations. Reject a candidate
    // only when its nearest possible distance exceeds another candidate's farthest possible
    // distance. This is independent of registration order and route reachability. All reads
    // belong to this pinned graph revision; a farther floor cannot win just by route cost.
    std::erase_if(projections, [&](const EndpointProjection& projection) {
        return projection.distance - projection.tolerance > nearestUpperBound + 1.0e-4F;
    });
    return projections.empty() ? projectionFailure : std::nullopt;
}

DomainRouteSearchResult materializeRoute(const MultiDomainGraph& graph,
                                         std::span<const RouteLeg> legs,
                                         SearchNode goalNode,
                                         Vec3 goalRequest,
                                         std::optional<Path> goalPath,
                                         PathStatus status,
                                         std::string message,
                                         std::size_t expansions,
                                         ProviderQueryReadSet readSet,
                                         const QueryOptions& options,
                                         foundation_detail::BudgetMemoryResource* memory) {
    DomainRoute route{memory};
    route.goalProvider = goalNode.provider;
    route.goalRequest = goalRequest;
    const auto materialize = [&](SearchNode from,
                                 Vec3 to,
                                 std::optional<Path>& cached,
                                 bool partial) -> std::optional<PathResult> {
        if (cached)
            return std::nullopt;
        auto result =
            readSet.find(from.provider, graph.provider(from.provider), from.position, to, options);
        if (!(partial ? usable(result) : reachesRequestedEndpoint(result)))
            return result;
        cached = std::move(result.path);
        return std::nullopt;
    };
    if (auto error = materialize(goalNode, goalRequest, goalPath, status == PathStatus::partial))
        return {error->status,
                error->message.empty() ? "selected goal path could not be materialized"
                                       : std::move(error->message),
                {},
                expansions,
                {}};
    route.goalPath = std::move(*goalPath);
    route.steps.reserve(legs.size());
    for (auto& leg : legs) {
        const auto& orientation = graph.orientations()[leg.orientation];
        if (auto error = materialize(leg.source, orientation.entry, *leg.path, false))
            return {error->status,
                    error->message.empty() ? "selected provider segment could not be materialized"
                                           : std::move(error->message),
                    {},
                    expansions,
                    {}};
        route.steps.push_back(
            {leg.orientation, std::move(**leg.path), orientation.entry, orientation.exit});
    }
    return {status, std::move(message), std::move(route), expansions, std::move(readSet)};
}
} // namespace beyond_the_stars::multi_domain_detail
