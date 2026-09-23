#include <beyond_the_stars/planning/multi_domain/route_search_support.h>

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <utility>

#include "beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_graph.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_route_search.h"
#include "beyond_the_stars/planning/multi_domain/provider_query_read_set.h"

namespace beyond_the_stars::multi_domain_detail {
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
