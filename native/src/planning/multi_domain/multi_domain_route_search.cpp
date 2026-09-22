#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_route_search.h>
#include <beyond_the_stars/planning/multi_domain/provider_query_read_set.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <queue>
#include <string>
#include <utility>

namespace beyond_the_stars::multi_domain_detail {
namespace {

constexpr std::size_t invalidIndex = std::numeric_limits<std::size_t>::max();

struct SearchNode {
    NavProviderId provider{};
    Vec3 position{};
    bool operator==(const SearchNode&) const noexcept = default;
};

struct SearchNodeHash {
    std::size_t operator()(const SearchNode& node) const noexcept {
        return std::hash<NavProviderId>{}(node.provider)
               ^ std::rotl(std::hash<float>{}(node.position.x), 1)
               ^ std::rotl(std::hash<float>{}(node.position.y), 2)
               ^ std::rotl(std::hash<float>{}(node.position.z), 3);
    }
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

std::optional<PathStatus> interrupted(const QueryOptions& options) {
    const auto status = query_detail::interruptionStatus(options.execution);
    return status == PathStatus::success ? std::nullopt : std::optional{status};
}

DomainRouteSearchResult interruptionResult(PathStatus status, std::size_t expansions) {
    return {status,
            status == PathStatus::cancelled ? "multi-domain query cancelled"
                                            : "multi-domain query deadline exceeded",
            {},
            expansions,
            {}};
}

bool usable(const PathEstimate& result) {
    return result && std::isfinite(result.cost) && result.cost >= 0.0F;
}

bool reachesRequestedEndpoint(const PathEstimate& result) {
    return result.status == PathStatus::success && std::isfinite(result.cost)
           && result.cost >= 0.0F;
}

bool usable(const PathResult& result) {
    return result && std::isfinite(result.path.cost) && result.path.cost >= 0.0F;
}

bool reachesRequestedEndpoint(const PathResult& result) {
    return result.status == PathStatus::success && std::isfinite(result.path.cost)
           && result.path.cost >= 0.0F;
}

} // namespace

DomainRouteSearchResult
MultiDomainRouteSearch::find(const MultiDomainGraph& graph,
                             Vec3 start,
                             Vec3 goal,
                             const QueryOptions& queryOptions,
                             const MultiDomainSettings& settings,
                             foundation_detail::BudgetMemoryResource* memory) {
    if (!start.finite() || !goal.finite() || !queryOptions.valid() || !settings.valid())
        return {PathStatus::invalidRequest, "invalid multi-domain query", {}, 0, {}};
    if (const auto status = interrupted(queryOptions))
        return interruptionResult(*status, 0);
    if (graph.providers().empty())
        return {PathStatus::invalidRequest, "multi-domain planner has no providers", {}, 0, {}};
    if (graph.transitions().size() > settings.maximumTransitions)
        return {PathStatus::budgetExceeded, "multi-domain transition budget exceeded", {}, 0, {}};

    // The immutable graph is pinned by findPath for the whole query. Borrow its ownership entries
    // instead of incrementing/decrementing shared owners for every orientation and search state.
    const auto providerAllowed = [&](const std::shared_ptr<const INavigationProvider>& provider) {
        return provider && provider->valid() && settings.allowedDomains.allows(provider->domain());
    };

    ProviderQueryReadSet readSet{memory};
    struct EndpointProjection {
        NavProviderId provider{};
        float distance{};
        float tolerance{};
    };
    const auto projectEndpoint = [&](Vec3 point, auto& projections) -> std::optional<PathStatus> {
        if (!settings.nearestEndpointProjection)
            return std::nullopt;
        float nearestUpperBound = std::numeric_limits<float>::infinity();
        std::optional<PathStatus> projectionFailure;
        QueryOptions projectionOptions = queryOptions;
        projectionOptions.search.allowPartial = false;
        for (const ProviderEntry& entry : graph.providers()) {
            if (!providerAllowed(entry.provider) || !entry.provider->bounds().contains(point))
                continue;
            if (const auto status = interrupted(queryOptions))
                return status;
            const auto projection =
                readSet.estimate(entry.id, entry.provider, point, point, projectionOptions);
            if (projection.status == PathStatus::cancelled
                || projection.status == PathStatus::timedOut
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
    };
    foundation_detail::BudgetVector<EndpointProjection> startProjections{memory};
    foundation_detail::BudgetVector<EndpointProjection> goalProjections{memory};
    for (const auto& [point, projections] :
         {std::pair{start, &startProjections}, std::pair{goal, &goalProjections}}) {
        if (const auto status = projectEndpoint(point, *projections))
            return {*status, "multi-domain endpoint projection failed", {}, 0, {}};
    }
    if (settings.nearestEndpointProjection && startProjections.empty()) {
        const bool inside = std::any_of(
            graph.providers().begin(), graph.providers().end(), [&](const ProviderEntry& entry) {
                return providerAllowed(entry.provider) && entry.provider->bounds().contains(start);
            });
        return {inside ? PathStatus::noPath : PathStatus::invalidRequest,
                "no navigation surface projects the requested start",
                {},
                0,
                {}};
    }
    if (settings.nearestEndpointProjection && goalProjections.empty()
        && !queryOptions.search.allowPartial)
        return {
            PathStatus::noPath, "no navigation surface projects the requested endpoint", {}, 0, {}};
    const auto admitsProjection = [&](NavProviderId provider, const auto& projections) {
        return !settings.nearestEndpointProjection
               || std::any_of(projections.begin(), projections.end(), [&](const auto& projection) {
                      return projection.provider == provider;
                  });
    };

    const auto maximumIndexCapacity = (std::numeric_limits<std::size_t>::max() - 1) / 2;
    if (graph.providers().size() > maximumIndexCapacity
        || graph.orientations().size() > maximumIndexCapacity - graph.providers().size())
        return {
            PathStatus::budgetExceeded, "multi-domain state index capacity exceeded", {}, 0, {}};
    const auto maximumNodes = graph.providers().size() + graph.orientations().size();
    foundation_detail::BudgetVector<SearchNode> nodes{memory};
    nodes.reserve(maximumNodes);
    // At most half full, with indices into the already admitted node array. One allocation
    // avoids per-state hash-map nodes on every path query; exact equality resolves collisions.
    foundation_detail::BudgetVector<std::size_t> nodeBuckets(
        maximumNodes * 2 + 1, invalidIndex, memory);
    const auto nodeAt = [&](NavProviderId provider, Vec3 position) {
        const SearchNode key{provider, position};
        auto bucket = SearchNodeHash{}(key) % nodeBuckets.size();
        while (nodeBuckets[bucket] != invalidIndex) {
            if (nodes[nodeBuckets[bucket]] == key)
                return nodeBuckets[bucket];
            if (++bucket == nodeBuckets.size())
                bucket = 0;
        }
        nodeBuckets[bucket] = nodes.size();
        nodes.push_back(key);
        return nodeBuckets[bucket];
    };
    for (const ProviderEntry& entry : graph.providers()) {
        if (providerAllowed(entry.provider) && entry.provider->bounds().contains(start)
            && admitsProjection(entry.id, startProjections))
            (void)nodeAt(entry.id, start);
    }
    const std::size_t seedCount = nodes.size();
    if (seedCount == 0)
        return {
            PathStatus::invalidRequest, "start is outside every navigation provider", {}, 0, {}};

    foundation_detail::BudgetVector<std::size_t> orientationNodes(
        graph.orientations().size(), invalidIndex, memory);
    for (std::size_t index = 0; index < graph.orientations().size(); ++index) {
        const OrientedTransition& orientation = graph.orientations()[index];
        if ((orientation.transition->action.valid()
             && !settings.actions.allows(orientation.transition->action))
            || !providerAllowed(graph.provider(orientation.from))
            || !providerAllowed(graph.provider(orientation.to)))
            continue;
        // Future provider queries depend on provider and position, not the incoming link.
        // Compare exact coordinates: nearby portal endpoints must remain distinct states.
        orientationNodes[index] = nodeAt(orientation.to, orientation.exit);
    }

    foundation_detail::BudgetVector<SearchRecord> records(nodes.size(), memory);
    std::priority_queue<QueueEntry, foundation_detail::BudgetVector<QueueEntry>, QueueGreater>
        pending{QueueGreater{}, foundation_detail::BudgetVector<QueueEntry>{memory}};
    for (std::size_t index = 0; index < seedCount; ++index) {
        records[index].cost = 0.0F;
        pending.push({distance(nodes[index].position, goal), 0.0F, index});
    }

    std::size_t expansions{};
    float bestGoalCost = std::numeric_limits<float>::infinity();
    std::size_t bestGoalNode = invalidIndex;
    std::optional<Path> bestGoalPath;
    Vec3 bestGoalRequest = goal;
    float bestPartialRemaining = std::numeric_limits<float>::infinity();
    float bestPartialCost = std::numeric_limits<float>::infinity();
    std::size_t bestPartialNode = invalidIndex;
    std::optional<Path> bestPartialPath;
    Vec3 bestPartialRequest{};
    PathStatus providerFailureStatus{PathStatus::noPath};
    std::string providerFailureMessage;
    const auto rememberProviderFailure = [&](const auto& failure) {
        if (!failure.message.empty()
            && (providerFailureMessage.empty() || failure.status == PathStatus::budgetExceeded)) {
            providerFailureStatus = failure.status;
            providerFailureMessage = failure.message;
        }
    };
    const auto rememberPartial = [&](std::size_t node,
                                     Vec3 requestedEndpoint,
                                     PathEstimate& estimate,
                                     float prefixCost,
                                     bool localFrontier = false) {
        if (!queryOptions.search.allowPartial
            || (estimate.status != PathStatus::partial
                && (!localFrontier || estimate.status != PathStatus::success))
            || !estimate.endpoint.finite())
            return;
        const float remaining = distance(estimate.endpoint, goal);
        const float totalCost = prefixCost + estimate.cost;
        if (remaining + 1.0e-5F > bestPartialRemaining
            || (std::abs(remaining - bestPartialRemaining) <= 1.0e-5F
                && totalCost >= bestPartialCost))
            return;
        bestPartialRemaining = remaining;
        bestPartialCost = totalCost;
        bestPartialNode = node;
        bestPartialRequest = requestedEndpoint;
        bestPartialPath = std::move(estimate.materializedPath);
    };
    while (!pending.empty() && expansions < settings.maximumHighLevelExpansions) {
        if (const auto status = interrupted(queryOptions))
            return interruptionResult(*status, expansions);

        const QueueEntry current = pending.top();
        pending.pop();
        SearchRecord& currentRecord = records[current.node];
        if (currentRecord.closed || current.pathCost > currentRecord.cost + 1.0e-5F)
            continue;
        if (current.priority >= bestGoalCost)
            break;
        currentRecord.closed = true;
        ++expansions;

        const SearchNode& currentNode = nodes[current.node];
        const auto& currentProvider = graph.provider(currentNode.provider);
        if (!currentProvider || !currentProvider->valid())
            continue;

        if (currentProvider->bounds().contains(goal)
            && admitsProjection(currentNode.provider, goalProjections)) {
            PathEstimate finalPath = readSet.estimate(
                currentNode.provider, currentProvider, currentNode.position, goal, queryOptions);
            if (finalPath.status == PathStatus::cancelled
                || finalPath.status == PathStatus::timedOut)
                return interruptionResult(finalPath.status, expansions);
            if (usable(finalPath) && current.pathCost + finalPath.cost < bestGoalCost) {
                if (finalPath.status == PathStatus::success) {
                    bestGoalCost = current.pathCost + finalPath.cost;
                    bestGoalNode = current.node;
                    bestGoalRequest = goal;
                    bestGoalPath = std::move(finalPath.materializedPath);
                } else {
                    rememberPartial(current.node, goal, finalPath, current.pathCost);
                }
            } else if (!usable(finalPath))
                rememberProviderFailure(finalPath);
        }

        for (const std::size_t orientationIndex : graph.outgoing(currentNode.provider)) {
            const std::size_t nextNode = orientationNodes[orientationIndex];
            if (nextNode == invalidIndex)
                continue;
            if (const auto status = interrupted(queryOptions))
                return interruptionResult(*status, expansions);

            // Closed states cannot be relaxed. A partial query may still find a useful
            // local frontier on this edge, so retain those provider estimates.
            if (records[nextNode].closed && !queryOptions.search.allowPartial)
                continue;

            const OrientedTransition& orientation = graph.orientations()[orientationIndex];
            PathEstimate segment = readSet.estimate(currentNode.provider,
                                                    currentProvider,
                                                    currentNode.position,
                                                    orientation.entry,
                                                    queryOptions);
            if (segment.status == PathStatus::cancelled || segment.status == PathStatus::timedOut)
                return interruptionResult(segment.status, expansions);
            // A partial provider path ends at a local frontier, not at orientation.entry. Treating
            // it as a graph edge makes the assembler bridge that missing distance with a fake
            // straight connector. Partial results are meaningful only for the final query result;
            // every internal graph edge must reach its requested transition endpoint.
            if (!reachesRequestedEndpoint(segment)) {
                if (segment.status == PathStatus::partial) {
                    rememberPartial(current.node, orientation.entry, segment, current.pathCost);
                    if (providerFailureMessage.empty()) {
                        providerFailureStatus = PathStatus::noPath;
                        providerFailureMessage =
                            "provider path does not reach the requested transition endpoint";
                    }
                } else {
                    rememberProviderFailure(segment);
                }
                continue;
            }

            const float candidate =
                current.pathCost + segment.cost + distance(orientation.entry, orientation.exit)
                + orientation.transition->traversalCost
                + (orientation.transition->action.valid() ? queryOptions.traversal.actionWeight
                                                          : 0.F);
            SearchRecord& nextRecord = records[nextNode];
            if (nextRecord.closed || candidate + 1.0e-5F >= nextRecord.cost)
                continue;
            nextRecord.cost = candidate;
            nextRecord.parent = current.node;
            nextRecord.incomingOrientation = orientationIndex;
            nextRecord.incomingPath = std::move(segment.materializedPath);
            pending.push(
                {candidate + distance(nodes[nextNode].position, goal), candidate, nextNode});
        }
    }

    // A streamed query may end before any provider containing the distant goal is connected. In
    // that case, progress to the best reachable edge of an already-expanded provider instead of
    // returning no route and forcing the host to stand still. Materialize candidates lazily after
    // graph search so ordinary complete routes pay no extra provider queries.
    if (bestGoalNode == invalidIndex && bestPartialNode == invalidIndex
        && queryOptions.search.allowPartial) {
        foundation_detail::BudgetVector<std::pair<float, std::size_t>> frontierCandidates{memory};
        frontierCandidates.reserve(records.size());
        for (std::size_t node = 0; node < records.size(); ++node) {
            if (!records[node].closed)
                continue;
            const auto& provider = graph.provider(nodes[node].provider);
            if (!provider || !provider->valid())
                continue;
            const Vec3 localGoal = provider->bounds().closestPoint(goal);
            frontierCandidates.emplace_back(distance(localGoal, goal), node);
        }
        std::ranges::sort(frontierCandidates);
        for (const auto& [remaining, node] : frontierCandidates) {
            static_cast<void>(remaining);
            const auto& provider = graph.provider(nodes[node].provider);
            const Vec3 localGoal = provider->bounds().closestPoint(goal);
            PathEstimate frontier = readSet.estimate(
                nodes[node].provider, provider, nodes[node].position, localGoal, queryOptions);
            if (frontier.status == PathStatus::cancelled || frontier.status == PathStatus::timedOut)
                return interruptionResult(frontier.status, expansions);
            if (!usable(frontier))
                continue;
            rememberPartial(node, localGoal, frontier, records[node].cost, true);
            if (bestPartialNode != invalidIndex)
                break;
        }
    }

    PathStatus routeStatus = PathStatus::success;
    std::string routeMessage;
    if (bestGoalNode == invalidIndex && bestPartialNode != invalidIndex) {
        bestGoalNode = bestPartialNode;
        bestGoalRequest = bestPartialRequest;
        bestGoalPath = std::move(bestPartialPath);
        routeStatus = PathStatus::partial;
        routeMessage = "partial multi-domain path to the nearest reachable frontier";
    }
    if (bestGoalNode == invalidIndex) {
        const bool exhausted =
            !pending.empty() && expansions >= settings.maximumHighLevelExpansions;
        const bool hasProviderFailure = !exhausted && !providerFailureMessage.empty();
        return {exhausted            ? PathStatus::budgetExceeded
                : hasProviderFailure ? providerFailureStatus
                                     : PathStatus::noPath,
                exhausted            ? "multi-domain expansion budget exhausted"
                : hasProviderFailure ? providerFailureMessage
                                     : "no connected domain route",
                {},
                expansions,
                {}};
    }

    DomainRoute route{memory};
    route.goalProvider = nodes[bestGoalNode].provider;
    route.goalRequest = bestGoalRequest;
    const auto& goalProvider = graph.provider(route.goalProvider);
    if (bestGoalPath) {
        route.goalPath = std::move(*bestGoalPath);
    } else {
        PathResult materializedGoal = readSet.find(route.goalProvider,
                                                   goalProvider,
                                                   nodes[bestGoalNode].position,
                                                   route.goalRequest,
                                                   queryOptions);
        const bool validMaterialization = routeStatus == PathStatus::success
                                              ? reachesRequestedEndpoint(materializedGoal)
                                              : usable(materializedGoal);
        if (!validMaterialization)
            return {materializedGoal.status,
                    materializedGoal.message.empty()
                        ? "selected goal path could not be materialized"
                        : std::move(materializedGoal.message),
                    {},
                    expansions,
                    {}};
        route.goalPath = std::move(materializedGoal.path);
    }

    foundation_detail::BudgetVector<std::size_t> selectedNodes{memory};
    for (std::size_t node = bestGoalNode; records[node].parent != invalidIndex;
         node = records[node].parent)
        selectedNodes.push_back(node);
    std::reverse(selectedNodes.begin(), selectedNodes.end());
    route.steps.reserve(selectedNodes.size());
    for (const std::size_t node : selectedNodes) {
        const std::size_t parent = records[node].parent;
        std::optional<Path>& cachedPath = records[node].incomingPath;
        if (!cachedPath) {
            const OrientedTransition& orientation =
                graph.orientations()[records[node].incomingOrientation];
            const auto& sourceProvider = graph.provider(nodes[parent].provider);
            PathResult materializedSegment = readSet.find(nodes[parent].provider,
                                                          sourceProvider,
                                                          nodes[parent].position,
                                                          orientation.entry,
                                                          queryOptions);
            if (!reachesRequestedEndpoint(materializedSegment))
                return {materializedSegment.status,
                        materializedSegment.message.empty()
                            ? "selected provider segment could not be materialized"
                            : std::move(materializedSegment.message),
                        {},
                        expansions,
                        {}};
            cachedPath = std::move(materializedSegment.path);
        }
        const auto& orientation = graph.orientations()[records[node].incomingOrientation];
        route.steps.push_back({records[node].incomingOrientation,
                               std::move(*cachedPath),
                               orientation.entry,
                               orientation.exit});
    }
    return {routeStatus, std::move(routeMessage), std::move(route), expansions, std::move(readSet)};
}

} // namespace beyond_the_stars::multi_domain_detail
