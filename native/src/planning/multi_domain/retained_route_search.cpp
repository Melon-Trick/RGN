#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_routes.h>
#include <beyond_the_stars/planning/multi_domain/retained_route_search.h>
#include <beyond_the_stars/planning/multi_domain/route_search_support.h>
#include <beyond_the_stars/world/topology/connectivity_snapshot.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

#include "beyond_the_stars/navigation/foundation/memory/budget_allocator.h"
#include "beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h"
#include "beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h"
#include "beyond_the_stars/navigation/foundation/navigation_action.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/planning/core/navigation_domain_route.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_domain_routes.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_graph.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_planner.h"
#include "beyond_the_stars/planning/multi_domain/multi_domain_route_search.h"
#include "beyond_the_stars/planning/multi_domain/provider_query_read_set.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

namespace beyond_the_stars {
using namespace multi_domain_detail;
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetOrderedMap;
namespace {
using NodeKey = std::tuple<NavProviderId, float, float, float>;
NodeKey key(SearchNode node) {
    return {node.provider, node.position.x, node.position.y, node.position.z};
}
struct CachedCost {
    std::uint64_t revision{};
    PathStatus status{};
    float cost{};
};
struct Candidate {
    std::uint64_t id{};
    SearchNode node;
};
struct SelectedEdge {
    SearchNode source;
    std::size_t orientation{invalidIndex};
};
template <class Set>
bool sameSet(const Set& first, const Set& second) {
    return first.allowsAll() == second.allowsAll() && first.values() == second.values();
}
} // namespace

struct NavigationDomainRoutes::Impl {
    NavigationIncrementalSettings settings;
    bool flow{};
    std::size_t expansionBudget{};
    std::shared_ptr<RetainedMemoryBudget> budget;
    NavigationIncrementalInfo lastInfo;
    mutable std::mutex mutex;
    std::shared_ptr<NavigationConnectivityGraph> connectivity;
    std::unique_ptr<NavigationIncrementalRoutes> solver;
    std::shared_ptr<const MultiDomainGraph> graph;
    std::optional<QueryPathPolicy> policy;
    QueryPolicySet custom;
    NavigationDomainSet domains;
    NavigationActionSet actions;
    Vec3 goal{};
    bool nearest{};
    SharedBudgetOrderedMap<NodeKey, std::uint64_t> identities;
    std::uint64_t nextIdentity{3};
    SharedBudgetOrderedMap<std::pair<std::uint64_t, std::size_t>, CachedCost> costs;
    SharedBudgetOrderedMap<NavProviderId, std::unique_ptr<NavigationProviderRoutes>> fine;

    Impl(const NavigationIncrementalSettings& limits, bool fullField)
        : settings(limits), flow(fullField), budget(limits.memoryBudget) {
        if (!settings.valid())
            throw std::invalid_argument("invalid retained domain routing limits");
        reset();
    }
    void reset() {
        auto replacement = std::make_shared<NavigationConnectivityGraph>();
        auto search = std::make_unique<NavigationIncrementalRoutes>(
            replacement, NavigationIncrementalSettings{settings}.memory(budget));
        expansionBudget = settings.maximumExpansions;
        connectivity = std::move(replacement);
        solver = std::move(search);
        graph.reset();
        policy.reset();
        custom = {};
        decltype(identities)(decltype(identities)::allocator_type(budget.get())).swap(identities);
        decltype(costs)(decltype(costs)::allocator_type(budget.get())).swap(costs);
        decltype(fine)(decltype(fine)::allocator_type(budget.get())).swap(fine);
        nextIdentity = 3;
        lastInfo = {};
    }
};

NavigationDomainRoutes::NavigationDomainRoutes(const NavigationIncrementalSettings& settings,
                                               bool flow)
    : impl_(std::make_unique<Impl>(settings, flow)) {}
NavigationDomainRoutes::~NavigationDomainRoutes() = default;
NavigationIncrementalInfo NavigationDomainRoutes::info() const {
    std::lock_guard lock(impl_->mutex);
    return impl_->lastInfo;
}
NavigationIncrementalInfo NavigationDomainRoutes::providerInfo(NavProviderId provider) const {
    std::lock_guard lock(impl_->mutex);
    if (provider == 0) {
        NavigationIncrementalInfo total;
        total.status = impl_->fine.empty() ? PathStatus::invalidRequest : PathStatus::success;
        const auto add = [](std::size_t a, std::size_t b) {
            return a + std::min(b, std::numeric_limits<std::size_t>::max() - a);
        };
        for (const auto& [id, context] : impl_->fine) {
            static_cast<void>(id);
            if (!context)
                continue;
            const auto info = context->info();
            if (info.status != PathStatus::success)
                total.status = info.status;
            total.nodeCount = add(total.nodeCount, info.nodeCount);
            total.portalCount = add(total.portalCount, info.portalCount);
            total.expandedNodes = add(total.expandedNodes, info.expandedNodes);
            total.reusedNodes = add(total.reusedNodes, info.reusedNodes);
            total.queuedNodes = add(total.queuedNodes, info.queuedNodes);
        }
        return total;
    }
    const auto found = impl_->fine.find(provider);
    return found != impl_->fine.end() && found->second ? found->second->info()
                                                       : NavigationIncrementalInfo{};
}
void NavigationDomainRoutes::clear() {
    std::lock_guard lock(impl_->mutex);
    impl_->reset();
}

DomainRouteSearchResult RetainedRouteAccess::find(NavigationDomainRoutes& retained,
                                                  std::shared_ptr<const MultiDomainGraph> graph,
                                                  Vec3 start,
                                                  Vec3 goal,
                                                  const QueryOptions& requested,
                                                  const MultiDomainSettings& settings,
                                                  foundation_detail::BudgetMemoryResource* memory) {
    auto& state = *retained.impl_;
    std::lock_guard lock(state.mutex);
    const auto failure = [](PathStatus status, const char* message) -> DomainRouteSearchResult {
        return {status, message, {}, 0, {}};
    };
    auto options = requested;
    if (!start.finite() || !goal.finite() || !options.valid() || !settings.valid())
        return failure(PathStatus::invalidRequest, "invalid retained domain request");
    if (options.search.allowPartial)
        return failure(PathStatus::invalidRequest, "retained goal routing requires complete paths");
    if (const auto status = interrupted(options))
        return interruptionResult(*status, 0);
    if (state.settings.memoryBudget && options.execution.memoryBudget
        && state.settings.memoryBudget != options.execution.memoryBudget)
        return failure(PathStatus::invalidRequest, "service and query memory ledgers differ");
    if (state.settings.memoryBudget)
        options.execution.memoryBudget = state.settings.memoryBudget;
    if (state.budget != options.execution.memoryBudget) {
        state.budget = options.execution.memoryBudget;
        state.reset();
    }
    std::optional<foundation_detail::BudgetMemoryResource> localMemory;
    if (!memory && state.budget) {
        localMemory.emplace(*state.budget);
        memory = &*localMemory;
    }
    if (graph->providers().size() > state.settings.maximumNodes
        || graph->transitions().size() > settings.maximumTransitions
        || graph->orientations().size()
               > state.settings.maximumNodes
                     - std::min<std::size_t>(2, state.settings.maximumNodes))
        return failure(PathStatus::budgetExceeded, "retained domain node quota exceeded");

    if (state.graph != graph || state.policy != options.pathPolicy()
        || state.custom != options.policies || state.goal != goal
        || !sameSet(state.domains, settings.allowedDomains)
        || !sameSet(state.actions, settings.actions)
        || state.nearest != settings.nearestEndpointProjection) {
        state.costs.clear();
        if (state.graph != graph)
            std::erase_if(state.fine,
                          [&](const auto& entry) { return !graph->provider(entry.first); });
        state.graph = graph;
        state.policy = options.pathPolicy();
        state.custom = options.policies;
        state.goal = goal;
        state.domains = settings.allowedDomains;
        state.actions = settings.actions;
        state.nearest = settings.nearestEndpointProjection;
    }
    ProviderQueryReadSet readSet{memory};
    foundation_detail::BudgetVector<EndpointProjection> startProjections{memory},
        goalProjections{memory};
    for (const auto& [point, projections] :
         {std::pair{start, &startProjections}, std::pair{goal, &goalProjections}})
        if (const auto status =
                projectEndpoint(*graph, point, *projections, options, settings, readSet))
            return failure(*status, "retained endpoint projection failed");
    const auto admits = [&](NavProviderId id, const auto& projections) {
        return !settings.nearestEndpointProjection
               || std::ranges::any_of(projections,
                                      [id](const auto& p) { return p.provider == id; });
    };
    std::vector<SearchNode> starts;
    std::vector<NavProviderId> goals;
    for (const auto& entry : graph->providers()) {
        if (!providerAllowed(entry.provider, settings))
            continue;
        if (entry.provider->bounds().contains(start) && admits(entry.id, startProjections))
            starts.push_back({entry.id, start});
        if (entry.provider->bounds().contains(goal) && admits(entry.id, goalProjections))
            goals.push_back(entry.id);
    }
    if (starts.empty()) {
        const bool inside = std::ranges::any_of(graph->providers(), [&](const auto& entry) {
            return providerAllowed(entry.provider, settings)
                   && entry.provider->bounds().contains(start);
        });
        return failure(inside ? PathStatus::noPath : PathStatus::invalidRequest,
                       "no provider projects retained route start");
    }
    if (goals.empty())
        return failure(PathStatus::noPath, "no provider projects retained route goal");

    // Stable positions identify landing states, irrespective of incoming transition identity.
    // Bound historical identities too. A full reset retires old solver values before recycling IDs.
    if (state.identities.size() > state.settings.maximumNodes - graph->orientations().size()
        || state.nextIdentity
               > std::numeric_limits<std::uint64_t>::max() - graph->orientations().size()) {
        state.reset();
    }
    std::vector<Candidate> candidates;
    std::vector<std::uint64_t> targets(graph->orientations().size());
    for (std::size_t index = 0; index < graph->orientations().size(); ++index) {
        const auto& edge = graph->orientations()[index];
        if ((edge.transition->action.valid() && !settings.actions.allows(edge.transition->action))
            || !providerAllowed(graph->provider(edge.from), settings)
            || !providerAllowed(graph->provider(edge.to), settings))
            continue;
        const SearchNode node{edge.to, edge.exit};
        auto [position, inserted] = state.identities.try_emplace(key(node), state.nextIdentity);
        if (inserted)
            ++state.nextIdentity;
        targets[index] = position->second;
        candidates.push_back({position->second, node});
    }
    std::ranges::sort(candidates, {}, &Candidate::id);
    candidates.erase(std::unique(candidates.begin(),
                                 candidates.end(),
                                 [](const auto& a, const auto& b) { return a.id == b.id; }),
                     candidates.end());
    std::vector<NavigationConnectivityNode> nodes{{1, {goal, goal}}, {2, {start, start}}};
    for (const auto& candidate : candidates)
        nodes.push_back({candidate.id, {candidate.node.position, candidate.node.position}});
    if (nodes.size() > state.settings.maximumNodes)
        return failure(PathStatus::budgetExceeded, "retained domain node quota exceeded");

    const auto fineSearch = [&](SearchNode from, Vec3 destination) -> std::optional<PathResult> {
        if (!state.settings.useFineGraph)
            return std::nullopt;
        const auto& provider = graph->provider(from.provider);
        if (provider->queryCapabilities().support(QueryFeature::retainedFineRouting)
            != QueryFeatureSupport::supported)
            return PathResult{
                PathStatus::invalidRequest, {}, "provider has no retained fine graph"};
        auto& context = state.fine[from.provider];
        if (!context)
            context =
                std::make_unique<NavigationProviderRoutes>(provider, state.settings, state.flow);
        if (!context->source(provider))
            return PathResult{PathStatus::invalidRequest, {}, "fine provider replacement refused"};
        return readSet.retained(from.provider, provider, [&] {
            return context->find(from.position, destination, options);
        });
    };
    std::vector<NavigationPortal> portals;
    std::vector<SelectedEdge> selected;
    std::optional<PathStatus> error;
    std::size_t evaluated{};
    const auto add = [&](Candidate from,
                         Vec3 destination,
                         std::uint64_t target,
                         Vec3 targetPosition,
                         std::size_t orientation) {
        if (error || from.id == target)
            return;
        if (const auto status = interrupted(options)) {
            error = status;
            return;
        }
        if (++evaluated > state.settings.maximumPortals) {
            error = PathStatus::budgetExceeded;
            return;
        }
        const auto& provider = graph->provider(from.node.provider);
        const auto revision = provider->queryRevision();
        if (!revision) {
            error = PathStatus::staleVolume;
            return;
        }
        const auto cacheKey = std::pair{from.id, orientation};
        auto cached = state.costs.find(cacheKey);
        float cost{};
        PathStatus status{};
        if (from.id != 2 && cached != state.costs.end() && cached->second.revision == revision) {
            if (!readSet.observe(from.node.provider, provider, *revision)) {
                error = PathStatus::staleVolume;
                return;
            }
            status = cached->second.status;
            cost = cached->second.cost;
        } else {
            if (auto result = fineSearch(from.node, destination)) {
                status = result->status;
                cost = result->path.cost;
            } else {
                const auto estimate = readSet.estimate(
                    from.node.provider, provider, from.node.position, destination, options);
                status =
                    estimate.status == PathStatus::partial ? PathStatus::noPath : estimate.status;
                cost = estimate.cost;
            }
            if (from.id != 2 && (status == PathStatus::success || status == PathStatus::noPath)) {
                if (state.costs.size() >= state.settings.maximumPortals
                    && cached == state.costs.end())
                    state.costs.clear();
                state.costs[cacheKey] = {*revision, status, cost};
            }
        }
        if (status == PathStatus::noPath)
            return;
        if (status != PathStatus::success || !std::isfinite(cost) || cost < 0) {
            error = status == PathStatus::success ? PathStatus::invalidRequest : status;
            return;
        }
        if (orientation != invalidIndex)
            cost += graph->orientations()[orientation].transition->traversalCost;
        if (!std::isfinite(cost)) {
            error = PathStatus::invalidRequest;
            return;
        }
        portals.push_back(
            {from.id, target, from.node.position, targetPosition, cost, selected.size()});
        selected.push_back({from.node, orientation});
    };
    const auto connect = [&](Candidate from) {
        if (error)
            return;
        if (std::ranges::find(goals, from.node.provider) != goals.end())
            add(from, goal, 1, goal, invalidIndex);
        for (const auto index : graph->outgoing(from.node.provider))
            if (!error && targets[index]) {
                const auto& edge = graph->orientations()[index];
                add(from, edge.entry, targets[index], edge.exit, index);
            }
    };
    for (const auto& candidate : candidates)
        connect(candidate);
    for (const auto& source : starts)
        connect({2, source});
    if (error)
        return failure(*error, "retained provider graph preparation refused");
    if (!readSet.current())
        return failure(PathStatus::staleVolume,
                       "provider changed during retained graph preparation");
    if (!connectivity_detail::SnapshotAccess::rebuild(
            *state.connectivity, nodes, portals, state.budget))
        return failure(PathStatus::invalidRequest, "invalid retained provider graph");
    const auto budget =
        std::min(state.settings.maximumExpansions, settings.maximumHighLevelExpansions);
    if (budget != state.expansionBudget) {
        state.solver = std::make_unique<NavigationIncrementalRoutes>(
            state.connectivity,
            NavigationIncrementalSettings{state.settings}.expansions(budget).memory(state.budget));
        state.expansionBudget = budget;
    }
    auto status = state.solver->refresh(1);
    state.lastInfo = state.solver->info();
    if (status != PathStatus::success)
        return failure(status, "retained graph refresh refused");
    std::size_t fieldExpansions{};
    if (state.flow) {
        state.lastInfo = state.solver->flowField().info;
        fieldExpansions = state.lastInfo.expandedNodes;
        status = state.lastInfo.status;
        if (status != PathStatus::success)
            return failure(status, "retained field repair refused");
    }
    auto route = state.solver->find(2);
    state.lastInfo = route.info;
    state.lastInfo.expandedNodes += fieldExpansions;
    if (route.info.status != PathStatus::success)
        return failure(route.info.status, "no retained provider route");
    if (const auto interruptedStatus = interrupted(options))
        return interruptionResult(*interruptedStatus, route.info.expandedNodes);
    foundation_detail::BudgetVector<RouteLeg> legs{memory};
    std::vector<std::optional<Path>> paths(route.route.portals.size());
    SearchNode goalNode;
    std::optional<Path> goalPath;
    for (std::size_t i = 0; i < route.route.portals.size(); ++i) {
        const auto& edge = selected.at(route.route.portals[i].userData);
        const auto destination =
            edge.orientation == invalidIndex ? goal : graph->orientations()[edge.orientation].entry;
        if (auto result = fineSearch(edge.source, destination)) {
            if (!reachesRequestedEndpoint(*result))
                return failure(result->status, "selected retained fine segment refused");
            paths[i] = std::move(result->path);
        }
        if (edge.orientation == invalidIndex) {
            goalNode = edge.source;
            goalPath = std::move(paths[i]);
        } else
            legs.push_back({edge.source, edge.orientation, &paths[i]});
    }
    return materializeRoute(*graph,
                            legs,
                            goalNode,
                            goal,
                            std::move(goalPath),
                            PathStatus::success,
                            {},
                            state.lastInfo.expandedNodes,
                            std::move(readSet),
                            options,
                            memory);
}
} // namespace beyond_the_stars
