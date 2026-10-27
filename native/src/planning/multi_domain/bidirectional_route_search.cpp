#include <rgn/planning/multi_domain/route_search_support.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <queue>
#include <span>
#include <string>
#include <utility>

#include "rgn/framework/memory/budget_allocator.h"
#include "rgn/framework/memory/budget_memory_resource.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/core/navigation_domain_route.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/query_options.h"
#include "rgn/planning/multi_domain/multi_domain_graph.h"
#include "rgn/planning/multi_domain/multi_domain_planner.h"
#include "rgn/planning/multi_domain/multi_domain_route_search.h"
#include "rgn/planning/multi_domain/provider_query_read_set.h"

namespace rgn::multi_domain_detail {
namespace {
// One synchronous query attempt owns queues, labels and provider provenance.
// The caller pins the graph and outlives all borrowed node/options views. No
// state escapes except the selected route and moved read-set. Provider queries
// keep their direction, interruption/refusal contracts and local work limits.
// Preparation, guidance/proof search and materialization share one cumulative
// expansion counter; reopening or freeing storage never refunds that work.
// Host costs may discount any region: geometric guidance supplies an upper-bound
// candidate only, never a lower bound. Dijkstra reopens all forward labels and
// retains the directed provider/action semantics. A quota-limited incumbent is
// feasible, not certified globally minimal, under MultiDomainSettings' contract.
// N nodes, T orientations and E implicit directed candidate edges: indexing is
// O(N log(N+1) + T), auxiliary labels/indices O(N+T), queued relaxations O(E).
// Reverse provider lookup/traversal costs O(T log(N+1) + E); heap operations
// cost O((N+E) log(N+E+1)). Oracle queries, their allocations and
// output-path materialization/reclamation have separate provider contracts.
// No asymptotic improvement is claimed. The feasibility/proof schedule below
// preserves the shared quota, cost expressions and source/quality contracts.
class BidirectionalAttempt final {
public:
    BidirectionalAttempt(const MultiDomainGraph& graph,
                         std::span<const SearchNode> nodes,
                         std::span<const std::size_t> orientationNodes,
                         std::size_t seedCount,
                         Vec3 goal,
                         std::span<const NavProviderId> goalProviders,
                         const QueryOptions& options,
                         const MultiDomainSettings& settings,
                         ProviderQueryReadSet&& readSet,
                         foundation_detail::BudgetMemoryResource* memory)
        : graph_(graph), nodes_(nodes), orientationNodes_(orientationNodes), seedCount_(seedCount),
          goal_(goal), goalProviders_(goalProviders), options_(options), settings_(settings),
          readSet_(std::move(readSet)), memory_(memory),
          forward_(QueueGreater{}, foundation_detail::BudgetVector<QueueEntry>{memory}),
          reverse_(QueueGreater{}, foundation_detail::BudgetVector<QueueEntry>{memory}),
          fromStart_(nodes.size(), memory), toGoal_(nodes.size(), memory),
          incoming_(nodes.size(), invalidIndex, memory),
          nextOrientation_(orientationNodes.size(), invalidIndex, memory), byProvider_(memory),
          guideDistances_(memory) {}
    DomainRouteSearchResult run() {
        indexIncoming();
        prepareGuidance();
        seedForward();
        if (const auto status = seedGoals())
            return interruptionResult(*status, expansions_);
        while (expansions_ < settings_.maximumHighLevelExpansions) {
            finishGuidanceIfNeeded();
            clean(forward_, fromStart_);
            clean(reverse_, toGoal_);
            if (forward_.empty() || reverse_.empty()
                || (!guidance_ && forward_.top().pathCost + reverse_.top().pathCost >= best_))
                break;
            if (const auto status = interrupted(options_))
                return interruptionResult(*status, expansions_);
            const bool backwards = !guidance_ && reverseSettled_ < forwardSettled_;
            auto& queue = backwards ? reverse_ : forward_;
            auto& records = backwards ? toGoal_ : fromStart_;
            const auto current = queue.top();
            queue.pop();
            records[current.node].closed = true;
            ++expansions_;
            if (!guidance_)
                ++(backwards ? reverseSettled_ : forwardSettled_);
            if (const auto status = expand(current, backwards))
                return interruptionResult(*status, expansions_);
        }
        return meeting_ == invalidIndex ? noRoute() : materialize();
    }

private:
    using Queue =
        std::priority_queue<QueueEntry, foundation_detail::BudgetVector<QueueEntry>, QueueGreater>;
    using Records = foundation_detail::BudgetVector<SearchRecord>;
    void indexIncoming() {
        byProvider_.reserve(nodes_.size());
        for (std::size_t n = 0; n < nodes_.size(); ++n)
            byProvider_.push_back(n);
        std::ranges::sort(
            byProvider_, {}, [&](std::size_t n) { return std::pair{nodes_[n].provider, n}; });
        for (std::size_t i = 0; i < orientationNodes_.size(); ++i) {
            const auto n = orientationNodes_[i];
            if (n == invalidIndex)
                continue;
            nextOrientation_[i] = incoming_[n];
            incoming_[n] = i;
        }
    }
    void prepareGuidance() {
        // Two fronts can settle up to 2N labels. Keep the existing feasibility
        // stage when that worst case exceeds the caller's total quota B. This
        // cardinality test is structural; it grants no separate/default budget.
        guidance_ = nodes_.size() > settings_.maximumHighLevelExpansions / 2;
        guideDistances_.resize(guidance_ ? nodes_.size() : 0, 0.F);
    }
    void seedForward() {
        for (std::size_t n = 0; n < seedCount_; ++n) {
            fromStart_[n].cost = 0;
            forward_.push({guidance_ ? distance(nodes_[n].position, goal_) : 0.F, 0, n});
        }
    }
    void rememberFailure(const PathEstimate& estimate) {

        if (!estimate.message.empty()
            && (failureMessage_.empty() || estimate.status == PathStatus::budgetExceeded)) {
            failureStatus_ =
                estimate.status == PathStatus::partial ? PathStatus::noPath : estimate.status;
            failureMessage_ = estimate.message;
        }
    }
    void meet(std::size_t n) {

        const float candidate = fromStart_[n].cost + toGoal_[n].cost;
        if (candidate < best_) {
            best_ = candidate;
            meeting_ = n;
        }
    }
    std::optional<PathStatus> seedGoals() {
        // Virtual goal edges are directed local queries, exactly as in the forward search.
        for (std::size_t n = 0; n < nodes_.size(); ++n) {
            const auto& provider = graph_.provider(nodes_[n].provider);
            if (!provider->bounds().contains(goal_)
                || std::ranges::find(goalProviders_, nodes_[n].provider) == goalProviders_.end())
                continue;
            if (const auto status = interrupted(options_))
                return status;
            auto estimate = readSet_.estimate(
                nodes_[n].provider, provider, nodes_[n].position, goal_, options_);
            if (estimate.status == PathStatus::cancelled || estimate.status == PathStatus::timedOut)
                return estimate.status;
            if (!reachesRequestedEndpoint(estimate)) {
                rememberFailure(estimate);
                continue;
            }
            toGoal_[n].cost = estimate.cost;
            toGoal_[n].incomingPath = std::move(estimate.materializedPath);
            reverse_.push({estimate.cost, estimate.cost, n});
            meet(n);
        }
        return std::nullopt;
    }
    static void clean(Queue& queue, const Records& records) {

        while (!queue.empty()
               && (records[queue.top().node].closed
                   || queue.top().pathCost > records[queue.top().node].cost))
            queue.pop();
    }
    // Search for the first complete upper bound before restarting labels for
    // proof. An arbitrary quarter/256 cut repeated a discovered prefix before
    // either front could meet, losing feasible routes inside the same total B.
    // The enclosing loop still charges EVERY settlement to B, including reopened
    // labels. Once an incumbent exists, spend the remaining quota on Dijkstra;
    // keep its lower-bound stop, directions, refusals and publication guards.
    // This changes scheduling, not asymptotic complexity or quality contracts:
    // N/E storage and heap bounds above are unchanged; no extra allocation,
    // callback grant, retry or work refund. A quota-limited incumbent remains
    // feasible rather than globally optimal. Measurements and bounded limits:
    // test/benchmarks/reports/route-feasible-first-20261027/README.md.
    void finishGuidanceIfNeeded() {
        if (guidance_ && (meeting_ != invalidIndex || forward_.empty())) {
            guidance_ = false;
            forward_ = Queue{QueueGreater{}, foundation_detail::BudgetVector<QueueEntry>{memory_}};
            for (std::size_t n = 0; n < nodes_.size(); ++n) {
                fromStart_[n].closed = false;
                if (std::isfinite(fromStart_[n].cost))
                    forward_.push({fromStart_[n].cost, fromStart_[n].cost, n});
            }
        }
    }
    std::optional<PathStatus> relax(std::size_t predecessor,
                                    std::size_t orientationIndex,
                                    std::size_t successor,
                                    const QueueEntry& current,
                                    bool backwards) {
        auto& records = backwards ? toGoal_ : fromStart_;
        auto& queue = backwards ? reverse_ : forward_;

        const auto target = backwards ? predecessor : successor;
        if (records[target].closed)
            return std::nullopt;
        if (const auto status = interrupted(options_))
            return status;
        const auto& orientation = graph_.orientations()[orientationIndex];
        const auto& source = nodes_[predecessor];
        auto& record = records[target];
        if (transitionCannotImprove(current.pathCost, record.cost, orientation, options_.traversal))
            return std::nullopt;
        // Reverse expansion enumerates predecessors; never reverse a provider query or action.
        auto segment = readSet_.estimate(source.provider,
                                         graph_.provider(source.provider),
                                         source.position,
                                         orientation.entry,
                                         options_);
        if (segment.status == PathStatus::cancelled || segment.status == PathStatus::timedOut)
            return segment.status;
        if (!reachesRequestedEndpoint(segment)) {
            rememberFailure(segment);
            return std::nullopt;
        }
        const float candidate =
            transitionPathCost(current.pathCost, segment.cost, orientation, options_.traversal);
        if (!std::isfinite(candidate) || candidate >= record.cost)
            return std::nullopt;
        record.cost = candidate;
        record.parent = current.node;
        record.incomingOrientation = orientationIndex;
        record.incomingPath = std::move(segment.materializedPath);
        if (guidance_)
            guideDistances_[target] = guideDistances_[current.node]
                                      + distance(source.position, orientation.entry)
                                      + distance(orientation.entry, orientation.exit);
        queue.push({guidance_ ? guideDistances_[target] + distance(nodes_[target].position, goal_)
                              : candidate,
                    candidate,
                    target});
        meet(target);
        return std::nullopt;
    }
    std::optional<PathStatus> expand(const QueueEntry& current, bool backwards) {
        if (backwards) {
            for (auto i = incoming_[current.node]; i != invalidIndex; i = nextOrientation_[i]) {
                const auto provider = graph_.orientations()[i].from;
                const auto range = std::ranges::equal_range(
                    byProvider_, provider, {}, [&](std::size_t n) { return nodes_[n].provider; });
                for (const auto predecessor : range)
                    if (const auto status = relax(predecessor, i, current.node, current, backwards))
                        return status;
            }
        } else {
            for (const auto i : graph_.outgoing(nodes_[current.node].provider)) {
                const auto successor = orientationNodes_[i];
                if (successor != invalidIndex)
                    if (const auto status = relax(current.node, i, successor, current, backwards))
                        return status;
            }
        }
        return std::nullopt;
    }
    DomainRouteSearchResult noRoute() {

        clean(forward_, fromStart_);
        clean(reverse_, toGoal_);
        const bool exhausted = !forward_.empty() && !reverse_.empty()
                               && expansions_ >= settings_.maximumHighLevelExpansions;
        return {exhausted ? PathStatus::budgetExceeded : failureStatus_,
                exhausted                 ? "multi-domain expansion budget exhausted"
                : failureMessage_.empty() ? "no connected domain route"
                                          : failureMessage_,
                {},
                expansions_,
                {}};
    }
    DomainRouteSearchResult materialize() {
        foundation_detail::BudgetVector<RouteLeg> legs{memory_};
        for (auto n = meeting_; fromStart_[n].parent != invalidIndex; n = fromStart_[n].parent) {
            auto& record = fromStart_[n];
            legs.push_back(
                {nodes_[record.parent], record.incomingOrientation, &record.incomingPath});
        }
        std::ranges::reverse(legs);
        auto n = meeting_;
        while (toGoal_[n].parent != invalidIndex) {
            auto& record = toGoal_[n];
            legs.push_back({nodes_[n], record.incomingOrientation, &record.incomingPath});
            n = record.parent;
        }
        return materializeRoute(graph_,
                                legs,
                                nodes_[n],
                                goal_,
                                std::move(toGoal_[n].incomingPath),
                                PathStatus::success,
                                {},
                                expansions_,
                                std::move(readSet_),
                                options_,
                                memory_);
    }
    const MultiDomainGraph& graph_;
    std::span<const SearchNode> nodes_;
    std::span<const std::size_t> orientationNodes_;
    std::size_t seedCount_;
    Vec3 goal_;
    std::span<const NavProviderId> goalProviders_;
    const QueryOptions& options_;
    const MultiDomainSettings& settings_;
    ProviderQueryReadSet readSet_;
    foundation_detail::BudgetMemoryResource* memory_;
    Queue forward_, reverse_;
    Records fromStart_, toGoal_;
    foundation_detail::BudgetVector<std::size_t> incoming_, nextOrientation_, byProvider_;
    bool guidance_{};
    foundation_detail::BudgetVector<float> guideDistances_;
    std::size_t expansions_{}, forwardSettled_{}, reverseSettled_{};
    std::size_t meeting_{invalidIndex};
    float best_{std::numeric_limits<float>::infinity()};
    PathStatus failureStatus_{PathStatus::noPath};
    std::string failureMessage_;
};
} // namespace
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
    return BidirectionalAttempt{graph,
                                nodes,
                                orientationNodes,
                                seedCount,
                                goal,
                                goalProviders,
                                options,
                                settings,
                                std::move(readSet),
                                memory}
        .run();
}
} // namespace rgn::multi_domain_detail
