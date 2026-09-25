#pragma once

#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_route_search.h>

#include <cmath>
#include <limits>
#include <optional>
#include <span>

namespace beyond_the_stars::multi_domain_detail {
constexpr std::size_t invalidIndex = std::numeric_limits<std::size_t>::max();

struct EndpointProjection {
    NavProviderId provider{};
    float distance{};
    float tolerance{};
};
inline bool providerAllowed(const std::shared_ptr<const INavigationProvider>& provider,
                            const MultiDomainSettings& settings) {
    return provider && provider->valid() && settings.allowedDomains.allows(provider->domain());
}
std::optional<PathStatus>
projectEndpoint(const MultiDomainGraph& graph,
                Vec3 point,
                foundation_detail::BudgetVector<EndpointProjection>& projections,
                const QueryOptions& queryOptions,
                const MultiDomainSettings& settings,
                ProviderQueryReadSet& readSet);

struct SearchNode {
    NavProviderId provider{};
    Vec3 position{};
    bool operator==(const SearchNode&) const noexcept = default;
};

struct SearchRecord {
    float cost{std::numeric_limits<float>::infinity()};
    std::size_t parent{invalidIndex};
    std::size_t incomingOrientation{invalidIndex};
    std::optional<Path> incomingPath;
    bool closed{};
};

struct QueueEntry {
    float priority{};
    float pathCost{};
    std::size_t node{};
};

struct QueueGreater {
    bool operator()(const QueueEntry& lhs, const QueueEntry& rhs) const noexcept {
        if (lhs.priority != rhs.priority)
            return lhs.priority > rhs.priority;
        if (lhs.pathCost != rhs.pathCost)
            return lhs.pathCost > rhs.pathCost;
        return lhs.node > rhs.node;
    }
};

inline std::optional<PathStatus> interrupted(const QueryOptions& options) {
    const auto status = query_detail::interruptionStatus(options.execution);
    return status == PathStatus::success ? std::nullopt : std::optional{status};
}

inline DomainRouteSearchResult interruptionResult(PathStatus status, std::size_t expansions) {
    return {status,
            status == PathStatus::cancelled ? "multi-domain query cancelled"
                                            : "multi-domain query deadline exceeded",
            {},
            expansions,
            {}};
}

inline bool usable(const PathEstimate& result) {
    return result && std::isfinite(result.cost) && result.cost >= 0.0F;
}

inline bool reachesRequestedEndpoint(const PathEstimate& result) {
    return result.status == PathStatus::success && std::isfinite(result.cost)
           && result.cost >= 0.0F;
}

inline bool usable(const PathResult& result) {
    return result && std::isfinite(result.path.cost) && result.path.cost >= 0.0F;
}

inline bool reachesRequestedEndpoint(const PathResult& result) {
    return result.status == PathStatus::success && std::isfinite(result.path.cost)
           && result.path.cost >= 0.0F;
}

struct RouteLeg {
    SearchNode source;
    std::size_t orientation{};
    // Borrowed from search records until synchronous materialization returns.
    std::optional<Path>* path{};
};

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
                                         foundation_detail::BudgetMemoryResource* memory);

DomainRouteSearchResult bidirectionalRouteSearch(const MultiDomainGraph& graph,
                                                 std::span<const SearchNode> nodes,
                                                 std::span<const std::size_t> orientationNodes,
                                                 std::size_t seedCount,
                                                 Vec3 goal,
                                                 std::span<const NavProviderId> goalProviders,
                                                 const QueryOptions& options,
                                                 const MultiDomainSettings& settings,
                                                 ProviderQueryReadSet readSet,
                                                 foundation_detail::BudgetMemoryResource* memory);
} // namespace beyond_the_stars::multi_domain_detail
