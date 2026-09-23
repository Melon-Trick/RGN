#include <beyond_the_stars/planning/multi_domain/route_search_support.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <queue>
#include <span>
#include <string>
#include <utility>

#include "beyond_the_stars/navigation/foundation/memory/budget_allocator.h"
#include "beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_domain_route.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_graph.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_planner.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_route_search.h"
#include "beyond_the_stars/planning/multi_domain/provider_query_read_set.h"

namespace beyond_the_stars::multi_domain_detail {
DomainRouteSearchResult bidirectionalRouteSearch(const MultiDomainGraph& graph,
                                                 std::span<const SearchNode> nodes,
                                                 std::span<const std::size_t> orientationNodes,
                                                 std::size_t seedCount,
                                                 Vec3 goal,
                                                 std::span<const NavProviderId> goalProviders,
                                                 const QueryOptions& options,
                                                 const MultiDomainSettings& settings,
                                                 ProviderQueryReadSet readSet,
                                                 foundation_detail::BudgetMemoryResource* memory) {
    // Host traversal policies may discount costs or penalize arbitrary regions. A geometric
    // heuristic has no guaranteed lower bound here. Bidirectional Dijkstra shares one quota
    // and searches directed edges in their original direction, including during the reverse
    // expansion. Provider-local algorithms and their budgets remain unchanged.
    using Queue =
        std::priority_queue<QueueEntry, foundation_detail::BudgetVector<QueueEntry>, QueueGreater>;
    Queue forward{QueueGreater{}, foundation_detail::BudgetVector<QueueEntry>{memory}};
    Queue reverse{QueueGreater{}, foundation_detail::BudgetVector<QueueEntry>{memory}};
    foundation_detail::BudgetVector<SearchRecord> fromStart(nodes.size(), memory);
    foundation_detail::BudgetVector<SearchRecord> toGoal(nodes.size(), memory);
    foundation_detail::BudgetVector<std::size_t> incoming(nodes.size(), invalidIndex, memory);
    foundation_detail::BudgetVector<std::size_t> nextOrientation(
        orientationNodes.size(), invalidIndex, memory);
    foundation_detail::BudgetVector<std::size_t> byProvider{memory};
    byProvider.reserve(nodes.size());
    for (std::size_t n = 0; n < nodes.size(); ++n)
        byProvider.push_back(n);
    std::ranges::sort(
        byProvider, {}, [&](std::size_t n) { return std::pair{nodes[n].provider, n}; });
    for (std::size_t i = 0; i < orientationNodes.size(); ++i) {
        const auto n = orientationNodes[i];
        if (n == invalidIndex)
            continue;
        nextOrientation[i] = incoming[n];
        incoming[n] = i;
    }
    // On graphs too large to settle within the quota, first establish a feasible upper bound.
    // This bounded geometric probe uses the real directed provider costs and consumes the SAME
    // expansion quota. It is not a heuristic lower bound. All labels are reopened afterwards
    // for Dijkstra; a quota-limited result retains the best complete route, as the forward
    // planner already does. No claim of optimality is made when the quota cuts search short.
    const auto guidanceBudget =
        nodes.size() > settings.maximumHighLevelExpansions / 2
            ? std::max<std::size_t>(
                  1, std::min<std::size_t>(256, settings.maximumHighLevelExpansions / 4))
            : 0;
    bool guidance = guidanceBudget != 0;
    foundation_detail::BudgetVector<float> guideDistances(guidance ? nodes.size() : 0, 0.F, memory);
    for (std::size_t n = 0; n < seedCount; ++n) {
        fromStart[n].cost = 0;
        forward.push({guidance ? distance(nodes[n].position, goal) : 0.F, 0, n});
    }
    std::size_t expansions{};
    std::size_t forwardSettled{}, reverseSettled{};
    std::size_t meeting = invalidIndex;
    float best = std::numeric_limits<float>::infinity();
    PathStatus failureStatus = PathStatus::noPath;
    std::string failureMessage;
    const auto failure = [&](const PathEstimate& estimate) {
        if (!estimate.message.empty()
            && (failureMessage.empty() || estimate.status == PathStatus::budgetExceeded)) {
            failureStatus =
                estimate.status == PathStatus::partial ? PathStatus::noPath : estimate.status;
            failureMessage = estimate.message;
        }
    };
    const auto meet = [&](std::size_t n) {
        const float candidate = fromStart[n].cost + toGoal[n].cost;
        if (candidate < best) {
            best = candidate;
            meeting = n;
        }
    };
    // Virtual goal edges are directed local queries, exactly as in the forward search.
    for (std::size_t n = 0; n < nodes.size(); ++n) {
        const auto& provider = graph.provider(nodes[n].provider);
        if (!provider->bounds().contains(goal)
            || std::ranges::find(goalProviders, nodes[n].provider) == goalProviders.end())
            continue;
        if (const auto status = interrupted(options))
            return interruptionResult(*status, expansions);
        auto estimate =
            readSet.estimate(nodes[n].provider, provider, nodes[n].position, goal, options);
        if (estimate.status == PathStatus::cancelled || estimate.status == PathStatus::timedOut)
            return interruptionResult(estimate.status, expansions);
        if (!reachesRequestedEndpoint(estimate)) {
            failure(estimate);
            continue;
        }
        toGoal[n].cost = estimate.cost;
        toGoal[n].incomingPath = std::move(estimate.materializedPath);
        reverse.push({estimate.cost, estimate.cost, n});
        meet(n);
    }
    const auto clean = [](Queue& queue, const auto& records) {
        while (!queue.empty()
               && (records[queue.top().node].closed
                   || queue.top().pathCost > records[queue.top().node].cost))
            queue.pop();
    };
    while (expansions < settings.maximumHighLevelExpansions) {
        if (guidance
            && (meeting != invalidIndex || expansions >= guidanceBudget || forward.empty())) {
            guidance = false;
            forward = Queue{QueueGreater{}, foundation_detail::BudgetVector<QueueEntry>{memory}};
            for (std::size_t n = 0; n < nodes.size(); ++n) {
                fromStart[n].closed = false;
                if (std::isfinite(fromStart[n].cost))
                    forward.push({fromStart[n].cost, fromStart[n].cost, n});
            }
        }
        clean(forward, fromStart);
        clean(reverse, toGoal);
        if (forward.empty() || reverse.empty()
            || (!guidance && forward.top().pathCost + reverse.top().pathCost >= best))
            break;
        if (const auto status = interrupted(options))
            return interruptionResult(*status, expansions);
        // Share expansion work evenly between fronts; local cost scales need not be symmetric.
        const bool backwards = !guidance && reverseSettled < forwardSettled;
        auto& queue = backwards ? reverse : forward;
        auto& records = backwards ? toGoal : fromStart;
        const auto current = queue.top();
        queue.pop();
        records[current.node].closed = true;
        ++expansions;
        if (!guidance)
            ++(backwards ? reverseSettled : forwardSettled);
        const auto relax = [&](std::size_t predecessor,
                               std::size_t orientationIndex,
                               std::size_t successor) -> std::optional<PathStatus> {
            const auto target = backwards ? predecessor : successor;
            if (records[target].closed)
                return std::nullopt;
            if (const auto status = interrupted(options))
                return status;
            const auto& orientation = graph.orientations()[orientationIndex];
            const auto& source = nodes[predecessor];
            // Reverse expansion enumerates predecessors; never reverse a provider query or action.
            auto segment = readSet.estimate(source.provider,
                                            graph.provider(source.provider),
                                            source.position,
                                            orientation.entry,
                                            options);
            if (segment.status == PathStatus::cancelled || segment.status == PathStatus::timedOut)
                return segment.status;
            if (!reachesRequestedEndpoint(segment)) {
                failure(segment);
                return std::nullopt;
            }
            const float candidate =
                current.pathCost + segment.cost + distance(orientation.entry, orientation.exit)
                + orientation.transition->traversalCost
                + (orientation.transition->action.valid() ? options.traversal.actionWeight : 0.F);
            auto& record = records[target];
            if (!std::isfinite(candidate) || candidate >= record.cost)
                return std::nullopt;
            record.cost = candidate;
            record.parent = current.node;
            record.incomingOrientation = orientationIndex;
            record.incomingPath = std::move(segment.materializedPath);
            if (guidance)
                guideDistances[target] = guideDistances[current.node]
                                         + distance(source.position, orientation.entry)
                                         + distance(orientation.entry, orientation.exit);
            queue.push({guidance ? guideDistances[target] + distance(nodes[target].position, goal)
                                 : candidate,
                        candidate,
                        target});
            meet(target);
            return std::nullopt;
        };
        if (backwards) {
            for (auto i = incoming[current.node]; i != invalidIndex; i = nextOrientation[i]) {
                const auto provider = graph.orientations()[i].from;
                const auto range = std::ranges::equal_range(
                    byProvider, provider, {}, [&](std::size_t n) { return nodes[n].provider; });
                for (const auto predecessor : range)
                    if (const auto status = relax(predecessor, i, current.node))
                        return interruptionResult(*status, expansions);
            }
        } else {
            for (const auto i : graph.outgoing(nodes[current.node].provider)) {
                const auto successor = orientationNodes[i];
                if (successor != invalidIndex)
                    if (const auto status = relax(current.node, i, successor))
                        return interruptionResult(*status, expansions);
            }
        }
    }
    if (meeting == invalidIndex) {
        clean(forward, fromStart);
        clean(reverse, toGoal);
        const bool exhausted = !forward.empty() && !reverse.empty()
                               && expansions >= settings.maximumHighLevelExpansions;
        return {exhausted ? PathStatus::budgetExceeded : failureStatus,
                exhausted                ? "multi-domain expansion budget exhausted"
                : failureMessage.empty() ? "no connected domain route"
                                         : failureMessage,
                {},
                expansions,
                {}};
    }
    foundation_detail::BudgetVector<RouteLeg> legs{memory};
    for (auto n = meeting; fromStart[n].parent != invalidIndex; n = fromStart[n].parent) {
        auto& record = fromStart[n];
        legs.push_back({nodes[record.parent], record.incomingOrientation, &record.incomingPath});
    }
    std::ranges::reverse(legs);
    auto n = meeting;
    while (toGoal[n].parent != invalidIndex) {
        auto& record = toGoal[n];
        legs.push_back({nodes[n], record.incomingOrientation, &record.incomingPath});
        n = record.parent;
    }
    return materializeRoute(graph,
                            legs,
                            nodes[n],
                            goal,
                            std::move(toGoal[n].incomingPath),
                            PathStatus::success,
                            {},
                            expansions,
                            std::move(readSet),
                            options,
                            memory);
}

} // namespace beyond_the_stars::multi_domain_detail
