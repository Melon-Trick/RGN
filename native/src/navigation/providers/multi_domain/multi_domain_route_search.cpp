#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_route_search.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <queue>
#include <string>
#include <utility>
#include <vector>

namespace beyond_the_stars::multi_domain_detail {
namespace {

constexpr std::size_t invalidIndex = std::numeric_limits<std::size_t>::max();

struct SearchNode {
    NavProviderId provider{};
    Vec3 position{};
    std::size_t orientation{invalidIndex};
};

struct SearchRecord {
    float cost{std::numeric_limits<float>::infinity()};
    std::size_t parent{invalidIndex};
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
    if (options.execution.cancellationFlag
        && options.execution.cancellationFlag->load(std::memory_order_relaxed))
        return PathStatus::cancelled;
    if (std::chrono::steady_clock::now() >= options.execution.deadline)
        return PathStatus::timedOut;
    return std::nullopt;
}

DomainRouteSearchResult interruptionResult(PathStatus status, std::size_t expansions) {
    return {status,
            status == PathStatus::cancelled ? "multi-domain query cancelled"
                                            : "multi-domain query deadline exceeded",
            {},
            expansions};
}

bool usable(const PathEstimate& result) {
    return result && std::isfinite(result.cost) && result.cost >= 0.0F;
}

bool usable(const PathResult& result) {
    return result && std::isfinite(result.path.cost) && result.path.cost >= 0.0F;
}

} // namespace

DomainRouteSearchResult MultiDomainRouteSearch::find(const MultiDomainGraph& graph,
                                                     Vec3 start,
                                                     Vec3 goal,
                                                     const QueryOptions& queryOptions,
                                                     const MultiDomainSettings& settings) {
    if (!start.finite() || !goal.finite() || !queryOptions.valid() || !settings.valid())
        return {PathStatus::invalidRequest, "invalid multi-domain query", {}, 0};
    if (const auto status = interrupted(queryOptions))
        return interruptionResult(*status, 0);
    if (graph.providers().empty())
        return {PathStatus::invalidRequest, "multi-domain planner has no providers", {}, 0};
    if (graph.transitions().size() > settings.maximumTransitions)
        return {PathStatus::budgetExceeded, "multi-domain transition budget exceeded", {}, 0};

    const auto providerAllowed = [&](NavProviderId id) {
        const auto provider = graph.provider(id);
        return provider && provider->valid() && settings.allowedDomains.allows(provider->domain());
    };

    std::vector<SearchNode> nodes;
    nodes.reserve(graph.providers().size() + graph.orientations().size());
    for (const ProviderEntry& entry : graph.providers()) {
        if (providerAllowed(entry.id) && entry.provider->bounds().contains(start))
            nodes.push_back({entry.id, start, invalidIndex});
    }
    const std::size_t seedCount = nodes.size();
    if (seedCount == 0)
        return {PathStatus::invalidRequest, "start is outside every navigation provider", {}, 0};

    std::vector<std::size_t> orientationNodes(graph.orientations().size(), invalidIndex);
    for (std::size_t index = 0; index < graph.orientations().size(); ++index) {
        const OrientedTransition& orientation = graph.orientations()[index];
        if ((orientation.transition.action.valid()
             && !settings.actions.allows(orientation.transition.action))
            || !providerAllowed(orientation.from) || !providerAllowed(orientation.to))
            continue;
        orientationNodes[index] = nodes.size();
        nodes.push_back({orientation.to, orientation.exit, index});
    }

    std::vector<SearchRecord> records(nodes.size());
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, QueueGreater> pending;
    for (std::size_t index = 0; index < seedCount; ++index) {
        records[index].cost = 0.0F;
        pending.push({distance(nodes[index].position, goal), 0.0F, index});
    }

    std::size_t expansions{};
    float bestGoalCost = std::numeric_limits<float>::infinity();
    std::size_t bestGoalNode = invalidIndex;
    std::optional<Path> bestGoalPath;
    PathStatus providerFailureStatus{PathStatus::noPath};
    std::string providerFailureMessage;
    const auto rememberProviderFailure = [&](const auto& failure) {
        if (!failure.message.empty()
            && (providerFailureMessage.empty() || failure.status == PathStatus::budgetExceeded)) {
            providerFailureStatus = failure.status;
            providerFailureMessage = failure.message;
        }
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
        const auto currentProvider = graph.provider(currentNode.provider);
        if (!currentProvider || !currentProvider->valid())
            continue;

        if (currentProvider->bounds().contains(goal)) {
            PathEstimate finalPath =
                currentProvider->estimatePath(currentNode.position, goal, queryOptions);
            if (finalPath.status == PathStatus::cancelled
                || finalPath.status == PathStatus::timedOut)
                return interruptionResult(finalPath.status, expansions);
            if (usable(finalPath) && current.pathCost + finalPath.cost < bestGoalCost) {
                bestGoalCost = current.pathCost + finalPath.cost;
                bestGoalNode = current.node;
                bestGoalPath = std::move(finalPath.materializedPath);
            } else if (!usable(finalPath))
                rememberProviderFailure(finalPath);
        }

        for (const std::size_t orientationIndex : graph.outgoing(currentNode.provider)) {
            const std::size_t nextNode = orientationNodes[orientationIndex];
            if (nextNode == invalidIndex)
                continue;
            if (const auto status = interrupted(queryOptions))
                return interruptionResult(*status, expansions);

            const OrientedTransition& orientation = graph.orientations()[orientationIndex];
            PathEstimate segment =
                currentProvider->estimatePath(currentNode.position, orientation.entry, queryOptions);
            if (segment.status == PathStatus::cancelled || segment.status == PathStatus::timedOut)
                return interruptionResult(segment.status, expansions);
            if (!usable(segment)) {
                rememberProviderFailure(segment);
                continue;
            }

            const float candidate = current.pathCost + segment.cost
                                    + distance(orientation.entry, orientation.exit)
                                    + orientation.transition.traversalCost;
            SearchRecord& nextRecord = records[nextNode];
            if (nextRecord.closed || candidate + 1.0e-5F >= nextRecord.cost)
                continue;
            nextRecord.cost = candidate;
            nextRecord.parent = current.node;
            nextRecord.incomingPath = std::move(segment.materializedPath);
            pending.push({candidate + distance(nodes[nextNode].position, goal),
                          candidate,
                          nextNode});
        }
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
                expansions};
    }

    DomainRoute route;
    route.goalProvider = nodes[bestGoalNode].provider;
    const auto goalProvider = graph.provider(route.goalProvider);
    if (bestGoalPath) {
        route.goalPath = std::move(*bestGoalPath);
    } else {
        PathResult materializedGoal =
            goalProvider->findPath(nodes[bestGoalNode].position, goal, queryOptions);
        if (!usable(materializedGoal))
            return {materializedGoal.status,
                    materializedGoal.message.empty() ? "selected goal path could not be materialized"
                                                     : std::move(materializedGoal.message),
                    {},
                    expansions};
        route.goalPath = std::move(materializedGoal.path);
    }

    std::vector<std::size_t> selectedNodes;
    for (std::size_t node = bestGoalNode; records[node].parent != invalidIndex;
         node = records[node].parent)
        selectedNodes.push_back(node);
    std::reverse(selectedNodes.begin(), selectedNodes.end());
    route.steps.reserve(selectedNodes.size());
    for (const std::size_t node : selectedNodes) {
        const std::size_t parent = records[node].parent;
        std::optional<Path>& cachedPath = records[node].incomingPath;
        if (!cachedPath) {
            const OrientedTransition& orientation = graph.orientations()[nodes[node].orientation];
            const auto sourceProvider = graph.provider(nodes[parent].provider);
            PathResult materializedSegment =
                sourceProvider->findPath(nodes[parent].position, orientation.entry, queryOptions);
            if (!usable(materializedSegment))
                return {materializedSegment.status,
                        materializedSegment.message.empty()
                            ? "selected provider segment could not be materialized"
                            : std::move(materializedSegment.message),
                        {},
                        expansions};
            cachedPath = std::move(materializedSegment.path);
        }
        route.steps.push_back({nodes[node].orientation, std::move(*cachedPath)});
    }
    return {PathStatus::success, {}, std::move(route), expansions};
}

} // namespace beyond_the_stars::multi_domain_detail
