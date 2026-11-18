// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/search_registry.h>
#include "support/cost_oracle.h"
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
constexpr SearchLimits limits{256, 1024, 1 << 20};
constexpr std::uint64_t credits = 100000;
std::string_view algorithm = searchAlgorithms::aStar;
struct Graph final : SearchSpace {
    std::vector<std::vector<SearchTransition>> edges;
    std::vector<double> heuristic;
    std::uint64_t goal;
    SourceRevision version{17, 1};
    std::function<void(WorkContext&)> onEvaluate, onExpand;
    SearchSourceStatus evaluationStatus{SearchSourceStatus::ready},
        expansionStatus{SearchSourceStatus::ready};
    SearchSourceStatus exhaustedStatus{SearchSourceStatus::ready};
    mutable unsigned exhaustionCalls{};
    std::function<void()> onExhaustion;
    std::optional<std::uint64_t> otherGoal;
    std::optional<SearchState> incomplete, unavailable;
    std::vector<SearchState> expansionOrder;
    bool inside{}, ignoreStop{}, skipMissing{};
    explicit Graph(std::size_t states) : edges(states), heuristic(states), goal(states - 1) {}
    void edge(std::uint64_t from, std::uint64_t to, double cost, int priority = 0) {
        edges.at(from).push_back({{to}, {from * 100 + to}, cost, priority});
    }
    SourceRevision revision() const noexcept override {
        return version;
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        ++exhaustionCalls;
        if (onExhaustion)
            onExhaustion();
        return exhaustedStatus;
    }
    bool skipIncompleteExpansions() const noexcept override {
        return skipMissing;
    }
    SearchEvaluation evaluate(SearchState state, WorkContext& context) override {
        require(!inside, "source callback nested");
        if (onEvaluate)
            onEvaluate(context);
        if (state.value >= edges.size())
            return {SearchSourceStatus::invalid, false, 0};
        if (unavailable == state)
            return {SearchSourceStatus::missingData, false, 0};
        return {evaluationStatus,
                state.value == goal || state.value == otherGoal,
                heuristic.at(state.value)};
    }
    SearchSourceStatus
    expand(SearchState state, SearchTransitionSink& sink, WorkContext& context) override {
        require(!inside, "source callback nested");
        inside = true;
        expansionOrder.push_back(state);
        struct Reset {
            bool& flag;
            ~Reset() {
                flag = false;
            }
        } reset{inside};
        if (onExpand)
            onExpand(context);
        for (const auto& edge : edges.at(state.value))
            if (!sink.offer(edge) && !ignoreStop)
                break;
        return incomplete == state ? SearchSourceStatus::missingData : expansionStatus;
    }
};
// Independent implicit source: no stored adjacency or coordinates, one action
// per integer state. Exercises substitution, not Ground/Volume qualification.
struct Chain final : SearchSpace {
    std::uint64_t goal;
    SourceRevision revision() const noexcept override {
        return {99, 2};
    }
    SearchEvaluation evaluate(SearchState s, WorkContext&) override {
        if (s.value > goal)
            return {SearchSourceStatus::invalid, false, 0};
        return {SearchSourceStatus::ready, s.value == goal, static_cast<double>(goal - s.value)};
    }
    SearchSourceStatus expand(SearchState s, SearchTransitionSink& sink, WorkContext&) override {
        if (s.value < goal)
            static_cast<void>(sink.offer({{s.value + 1}, {s.value}, 1, 0}));
        return SearchSourceStatus::ready;
    }
};
std::unique_ptr<SearchQuery>
query(SearchSpace& graph,
      WorkBudget& work,
      SearchLimits cap = limits,
      std::pmr::memory_resource& memory = *std::pmr::new_delete_resource()) {
    SearchRegistry registry;
    auto created = registry.create(algorithm, graph, {0}, work, cap, memory);
    require(created.status == SearchCreationStatus::ready && bool(created.query), "query creation");
    return std::move(created.query); // registry deliberately dies before query
}
SearchReport finish(SearchQuery& search, std::uint64_t slice = 1) {
    SearchReport report;
    do {
        report = search.advance(slice);
    } while (report.status == SearchStatus::inProgress);
    return report;
}
void expect(SearchSpace& graph, SearchStatus expected, SearchLimits cap = limits) {
    WorkBudget work(credits);
    auto search = query(graph, work, cap);
    const auto report = finish(*search);
    require(report.status == expected, "unexpected refusal/status");
    if (expected != SearchStatus::found)
        require(report.pathSize == 0 && report.cost == 0, "failed path published");
}
Graph roundedGraph(int exponent = 0, unsigned smallEdges = 4) {
    Graph graph(smallEdges + 3);
    const auto scale = std::ldexp(1., exponent), tiny = std::ldexp(1., exponent - 53);
    graph.edge(0, 1, scale * .5);
    graph.edge(1, 2, scale * .5);
    for (unsigned i = 2; i < smallEdges + 2; ++i)
        graph.edge(i, i + 1, tiny);
    graph.edge(0, graph.goal, std::nextafter(scale, std::numeric_limits<double>::infinity()));
    graph.heuristic[1] = scale * .5 + smallEdges * tiny;
    for (std::size_t i = 2; i < graph.edges.size(); ++i)
        graph.heuristic[i] = (graph.goal - i) * tiny;
    return graph;
}
Graph roundedGoals() {
    auto graph = roundedGraph();
    graph.edges.emplace_back();
    graph.heuristic.push_back(0);
    graph.otherGoal = graph.goal;
    graph.goal = graph.edges.size() - 1;
    graph.edges[0].back().target = {graph.goal};
    graph.edges[0].back().action = {graph.goal};
    return graph;
}
rgn_tests::CostOracle referenceCost(const Graph& graph) {
    std::vector<rgn_tests::CostOracle> distance(graph.edges.size());
    distance[0] = 0;
    // Independent Bellman-Ford reference, no production queue or heuristic.
    for (std::size_t pass = 1; pass < distance.size(); ++pass) {
        const auto old = distance;
        for (std::size_t from = 0; from < graph.edges.size(); ++from)
            for (const auto& edge : graph.edges[from])
                distance[edge.target.value] =
                    std::min(distance[edge.target.value], old[from] + edge.cost);
    }
    return graph.otherGoal ? std::min(distance[graph.goal], distance[*graph.otherGoal])
                           : distance[graph.goal];
}
void verifyPath(const Graph& graph, SearchQuery& query, const SearchReport& report) {
    const auto expected = referenceCost(graph);
    require(expected.finite()
                ? report.status == SearchStatus::found && report.cost == expected.rounded()
                : report.status == SearchStatus::noPath,
            "independent exact additive cost/status disagreement");
    if (report.status != SearchStatus::found)
        return;
    std::vector<SearchPathStep> path(report.pathSize);
    require(query.copyPath(path) == SearchCopyStatus::copied, "whole reference path copied");
    require(path.front().state == SearchState{0} && !path.front().action && path.front().cost == 0
                && (path.back().state.value == graph.goal
                    || path.back().state.value == graph.otherGoal),
            "reference endpoints/root");
    rgn_tests::CostOracle sum(0);
    for (std::size_t i = 1; i < path.size(); ++i) {
        const auto& edges = graph.edges[path[i - 1].state.value];
        const auto edge = std::find_if(edges.begin(), edges.end(), [&](const auto& e) {
            return e.target == path[i].state && path[i].action == e.action;
        });
        require(edge != edges.end(), "reference action has original direction");
        sum = sum + edge->cost;
        require(path[i].cost == sum.rounded(), "copied prefix is rounded once from exact actions");
    }
    require(sum == expected && sum.rounded() == report.cost,
            "selected chain is exactly optimal, not merely tied after rounding");
}
void roundedPaths() {
    std::size_t witnesses{}, oracles{};
    std::mt19937 random(20261105);
    for (int exponent : {-1021, -500, -1, 0, 1, 500, 1000}) {
        for (unsigned length : {2, 4, 8, 16}) {
            auto graph = roundedGraph(exponent, length);
            WorkBudget work(credits);
            auto candidate = query(graph, work);
            const auto report = finish(*candidate, length % 3 + 1);
            require(report.cost == referenceCost(graph).rounded(), "static exact witness cost");
            verifyPath(graph, *candidate, report);
            ++witnesses;
        }
        for (unsigned trial = 0; trial < 8; ++trial) {
            auto graph = roundedGraph(exponent);
            if (trial % 2) {
                graph.otherGoal = graph.goal - 1;
                graph.heuristic[*graph.otherGoal] = 0;
            }
            const auto scale = std::ldexp(1., exponent), tiny = std::ldexp(1., exponent - 53);
            for (unsigned edge = 0; edge < 20; ++edge) {
                const auto from = random() % graph.edges.size(), to = random() % graph.edges.size();
                const double extras[]{
                    0,
                    tiny,
                    scale * .5,
                    scale,
                    std::nextafter(scale, std::numeric_limits<double>::infinity())};
                const auto cost =
                    std::max(std::max(0., graph.heuristic[from] - graph.heuristic[to]),
                             extras[random() % 5]);
                auto& edges = graph.edges[from];
                const auto old = std::find_if(edges.begin(), edges.end(), [&](const auto& e) {
                    return e.target.value == to;
                });
                if (old == edges.end())
                    graph.edge(from, to, cost, random() % 8);
                else
                    old->cost = cost;
            }
            // Exact dyadic potential differences preserve REAL admissibility,
            // including when another goal shortens the heuristic target set.
            for (std::size_t from = 0; from < graph.edges.size(); ++from)
                for (auto& edge : graph.edges[from])
                    edge.cost = std::max(
                        edge.cost,
                        std::max(0., graph.heuristic[from] - graph.heuristic[edge.target.value]));
            for (bool reverse : {false, true}) {
                if (reverse) {
                    for (auto& edges : graph.edges)
                        std::reverse(edges.begin(), edges.end());
                    ++graph.version.revision;
                }
                WorkBudget work(credits);
                auto candidate = query(graph, work);
                verifyPath(graph, *candidate, finish(*candidate, reverse ? 1 : 3));
                ++oracles;
            }
        }
    }
    std::printf("rounded static witnesses=%zu scalar_oracle_queries=%zu\n", witnesses, oracles);
}
void paths() {
    roundedPaths();
    Graph graph(4);
    graph.edge(0, 1, 2);
    graph.edge(0, 2, 1);
    graph.edge(1, 3, 2);
    graph.edge(2, 1, .5);
    graph.heuristic = {3.5, 0, 2.5, 0}; // admissible but inconsistent: A must reopen
    WorkBudget work(credits);
    auto search = query(graph, work);
    const auto result = finish(*search);
    require(result.status == SearchStatus::found && result.cost == 3.5
                && result.statistics.expansions == (algorithm == searchAlgorithms::aStar ? 4 : 3),
            "ranking/reopening lost optimum");
    Graph ordered(4);
    ordered.edge(0, 1, 1);
    ordered.edge(0, 2, 2);
    ordered.edge(1, 3, 10);
    ordered.edge(2, 3, 1);
    WorkBudget zeroWork(credits);
    auto zero = query(ordered, zeroWork);
    const auto zeroResult = finish(*zero);
    const auto zeroOrder = ordered.expansionOrder;
    ordered.expansionOrder.clear();
    ordered.heuristic[1] = 10;
    ++ordered.version.revision;
    WorkBudget informedWork(credits);
    auto informed = query(ordered, informedWork);
    const auto informedResult = finish(*informed);
    require(zeroResult.cost == 3 && informedResult.cost == 3,
            "admissible heuristic variations preserve optimum");
    require(algorithm == searchAlgorithms::dijkstra ? ordered.expansionOrder == zeroOrder
                                                    : ordered.expansionOrder != zeroOrder,
            "Dijkstra ignores the source bound in ranking while A* uses it");
    Graph extreme(3);
    extreme.edge(0, 1, std::numeric_limits<double>::max());
    extreme.edge(1, 2, 0);
    extreme.heuristic[1] = std::numeric_limits<double>::max();
    WorkBudget extremeWork(credits);
    auto extremeQuery = query(extreme, extremeWork);
    const auto extremeResult = finish(*extremeQuery);
    require(algorithm == searchAlgorithms::dijkstra
                ? extremeResult.status == SearchStatus::found
                      && extremeResult.cost == std::numeric_limits<double>::max()
                : extremeResult.status == SearchStatus::numericRange,
            "Dijkstra must not add a numerically valid but unused heuristic");
    Graph cyclic(4);
    cyclic.edge(0, 0, 0);
    cyclic.edge(0, 1, 5);
    cyclic.edge(0, 2, 1);
    cyclic.edge(2, 1, 1);
    cyclic.edge(1, 2, 0);
    WorkBudget cycleWork(credits);
    auto cycle = query(cyclic, cycleWork);
    const auto absent = finish(*cycle);
    require(absent.status == SearchStatus::noPath && absent.statistics.staleEntries == 1,
            "stale queue/no path");
    Graph rootGoal(1);
    expect(rootGoal, SearchStatus::found);
    Graph partial(3);
    partial.edge(0, 1, 1);
    partial.exhaustedStatus = SearchSourceStatus::missingData;
    expect(partial, SearchStatus::missingData);
    require(partial.exhaustionCalls == 1, "exhaustion metadata consulted once");
    partial.edge(1, 2, 1);
    partial.exhaustionCalls = 0;
    expect(partial, SearchStatus::found);
    require(partial.exhaustionCalls == 0, "known route does not require global completeness");
    Chain chain;
    chain.goal = 12;
    WorkBudget chainWork(credits);
    auto implicit = query(chain, chainWork);
    const auto implicitResult = finish(*implicit);
    require(implicitResult.status == SearchStatus::found && implicitResult.cost == 12,
            "implicit source");
    // Independent Bellman-Ford reference, no production search implementation.
    std::mt19937 random(20261103);
    for (unsigned trial = 0; trial < 32; ++trial) {
        Graph sample(8);
        for (unsigned from = 0; from < 8; ++from)
            for (unsigned to = 0; to < 8; ++to)
                if (random() % 4 == 0)
                    sample.edge(from, to, random() % 8);
        if (algorithm == searchAlgorithms::dijkstra)
            for (unsigned i = 0; i < 7; ++i)
                sample.heuristic[i] = 100 + i + trial;
        WorkBudget sampleWork(credits);
        auto candidate = query(sample, sampleWork);
        const auto observed = finish(*candidate, trial % 3 + 1);
        verifyPath(sample, *candidate, observed);
        for (auto& neighbors : sample.edges)
            std::reverse(neighbors.begin(), neighbors.end());
        ++sample.version.revision;
        WorkBudget reorderedWork(credits);
        auto reordered = query(sample, reorderedWork);
        const auto reverse = finish(*reordered);
        require(reverse.status == observed.status && reverse.cost == observed.cost,
                "neighbor order changed cost/status");
    }
}
void identities() {
    {
        auto graph = roundedGoals();
        WorkBudget work(credits);
        auto candidate = query(graph, work);
        const auto pending = candidate->advance(1);
        require(pending.status == SearchStatus::inProgress && pending.pathSize == 0
                    && pending.cost == 0,
                "incomplete search never exposes a provisional path");
        std::array<SearchPathStep, 1> marker{{{{999}, {}, -1}}};
        require(candidate->copyPath(marker) == SearchCopyStatus::notReady && marker[0].cost == -1,
                "candidate never leaks a partial result");
        const auto report = finish(*candidate);
        verifyPath(graph, *candidate, report);
        std::vector<SearchPathStep> path(report.pathSize);
        require(candidate->copyPath(path) == SearchCopyStatus::copied
                    && path.back().state.value == graph.goal,
                "exact cost selects the cheaper goal despite forward-rounding artifacts");
    }
    {
        Graph graph(2);
        graph.edge(0, 1, 1);
        graph.heuristic[0] = 1;
        graph.exhaustedStatus = SearchSourceStatus::missingData;
        WorkBudget work(credits);
        auto candidate = query(graph, work);
        const auto report = finish(*candidate);
        require(report.status == SearchStatus::found && report.cost == 1
                    && graph.exhaustionCalls == 0,
                "empty frontier completes a candidate, never calls noPath completeness metadata");
    }
    if (algorithm == searchAlgorithms::aStar) {
        Graph graph(4);
        graph.edge(0, 3, 10);
        graph.edge(0, 2, 8);
        graph.edge(0, 1, 1);
        graph.edge(1, 2, 1);
        graph.heuristic = {0, 0, 100, 0};
        WorkBudget work(credits);
        auto candidate = query(graph, work);
        const auto report = finish(*candidate);
        verifyPath(graph, *candidate, report);
        require(
            report.statistics.queued == 2 && report.statistics.staleEntries == 0,
            "exact admissible keys may leave current and stale cheaper prefixes without scanning the Dijkstra ball");
    }
    Graph graph(4);
    // States 1 and 2 can denote the same position with spent/ready dash state.
    // The cheap spent state has no continuation; position-only merging fails.
    graph.edge(0, 1, 0);
    graph.edge(0, 2, 1);
    graph.edge(2, 3, 1);
    WorkBudget work(credits);
    auto search = query(graph, work);
    const auto report = finish(*search);
    require(report.status == SearchStatus::found && report.pathSize == 3
                && report.revision == graph.version,
            "state identity or provenance lost");
    const SearchPathStep marker{{999}, SearchAction{999}, -1};
    std::vector<SearchPathStep> output(3, marker);
    require(search->copyPath(std::span(output).first(2)) == SearchCopyStatus::bufferTooSmall
                && output[0].state == marker.state && output[1].cost == -1,
            "partial output");
    require(search->copyPath(output) == SearchCopyStatus::copied
                && output[0].state == SearchState{0} && !output[0].action
                && output[1].state == SearchState{2} && output[2].action == SearchAction{203}
                && output[2].cost == 2,
            "path/action copy");
    search.reset();
    require(output[2].state == SearchState{3}, "output tied to query lifetime");
    Graph ties(3);
    ties.goal = 1;
    ties.otherGoal = 2;
    ties.edge(0, 1, 1, 1);
    ties.edge(0, 2, 1, 7);
    WorkBudget tieWork(credits);
    auto preferred = query(ties, tieWork);
    finish(*preferred);
    std::array<SearchPathStep, 2> tiedPath;
    require(preferred->copyPath(tiedPath) == SearchCopyStatus::copied
                && tiedPath[1].state == SearchState{2},
            "priority tie break");
    ties.edges[0][1].cost = 2;
    WorkBudget costWork(credits);
    auto cheaper = query(ties, costWork);
    finish(*cheaper);
    require(cheaper->copyPath(tiedPath) == SearchCopyStatus::copied
                && tiedPath[1].state == SearchState{1},
            "priority overrode cost");
    ties.edges[0][1].cost = 1;
    ties.edges[0][1].priority = 1;
    WorkBudget fifoWork(credits);
    auto fifo = query(ties, fifoWork);
    finish(*fifo);
    require(fifo->copyPath(tiedPath) == SearchCopyStatus::copied
                && tiedPath[1].state == SearchState{1},
            "equal score/priority retains insertion order");
}
using Tracking = rgn_tests::TrackingResource;
void roundedResources() {
    auto graph = roundedGraph();
    Tracking memory;
    WorkBudget work(credits);
    auto candidate = query(graph, work, limits, memory);
    const auto report = finish(*candidate);
    require(report.status == SearchStatus::found && report.cost == referenceCost(graph).rounded(),
            "exact resource baseline");
    const auto needed = work.used();
    const auto allocations = memory.allocations, peak = memory.peak;
    candidate.reset();
    require(memory.live == 0, "rounded baseline cleanup");
    for (std::uint64_t n = 0; n < needed; ++n) {
        Tracking local;
        WorkBudget cut(n);
        auto stopped = query(graph, cut, limits, local);
        require(finish(*stopped).status == SearchStatus::workLimit
                    && stopped->report().pathSize == 0 && cut.used() <= n,
                "each work prefix including deferred completion refuses whole output");
        const auto used = cut.used();
        require(stopped->advance(1).status == SearchStatus::workLimit && cut.used() == used,
                "deferred goal cannot purchase a new grant");
        stopped.reset();
        require(local.live == 0, "rounded work refusal cleanup");
    }
    for (std::size_t n = 0; n < allocations; ++n) {
        Tracking local;
        local.successfulLimit = n;
        WorkBudget grant(credits);
        auto stopped = query(graph, grant, limits, local);
        require(finish(*stopped).status == SearchStatus::allocationFailure
                    && stopped->report().pathSize == 0,
                "allocation refusal discards provisional goal");
        stopped.reset();
        require(local.live == 0, "rounded allocation refusal cleanup");
    }
    {
        WorkBudget exact(needed);
        auto candidate = query(graph, exact);
        require(finish(*candidate, 99).status == SearchStatus::found && exact.used() == needed,
                "deferred completion is paid by the exact grant, independent of slicing");
    }
    expect(graph, SearchStatus::found, {256, 1024, peak});
    expect(graph, SearchStatus::memoryLimit, {256, 1024, peak - 1});
    std::printf("rounded resource work=%llu allocations=%zu peak=%zu control=%zu\n",
                static_cast<unsigned long long>(needed),
                allocations,
                peak,
                report.statistics.controlBytes);
}
void resources() {
    roundedResources();
    Graph graph(3);
    graph.edge(0, 1, 1);
    graph.edge(1, 2, 1);
    expect(graph, SearchStatus::stateLimit, {0, 8, 1 << 20});
    expect(graph, SearchStatus::frontierLimit, {8, 0, 1 << 20});
    expect(graph, SearchStatus::memoryLimit, {8, 8, 0});
    expect(graph, SearchStatus::stateLimit, {1, 8, 1 << 20});
    Graph fan(3);
    fan.edge(0, 1, 1);
    fan.edge(0, 2, 1);
    expect(fan, SearchStatus::frontierLimit, {8, 1, 1 << 20});
    WorkBudget noWork(0);
    auto stopped = query(graph, noWork);
    require(finish(*stopped).status == SearchStatus::workLimit, "zero work");
    WorkBudget all(credits);
    auto first = query(graph, all);
    const auto found = finish(*first, 99);
    WorkBudget sliced(credits);
    auto second = query(graph, sliced);
    const auto same = finish(*second, 1);
    require(found.status == SearchStatus::found && same.cost == found.cost
                && all.used() == sliced.used(),
            "slicing refunded/added work");
    WorkBudget exact(found.statistics.work);
    auto third = query(graph, exact);
    require(finish(*third).status == SearchStatus::found, "exact search credit boundary");
    std::array<SearchPathStep, 3> output{};
    require(third->copyPath(output) == SearchCopyStatus::workLimit
                && output[2].state == SearchState{},
            "output granted fresh credits");
    WorkBudget less(found.statistics.work - 1);
    auto fourth = query(graph, less);
    require(finish(*fourth).status == SearchStatus::workLimit, "work boundary exceeded");
    Tracking memory;
    WorkBudget memoryWork(credits);
    auto measured = query(graph, memoryWork, limits, memory);
    const auto report = finish(*measured);
    require(report.statistics.residentBytes == memory.live
                && report.statistics.peakBytes == memory.peak && memory.peak <= limits.maximumBytes,
            "memory accounting");
    const auto peak = memory.peak;
    const auto consumed = memoryWork.used();
    measured.reset();
    require(memory.live == 0 && memoryWork.used() == consumed, "free/refund/lifetime");
    std::printf(
        "resource-probe states=%zu queued=%zu peak=%zu control=%zu allocations=%zu work=%llu\n",
        report.statistics.states,
        report.statistics.queued,
        peak,
        report.statistics.controlBytes,
        memory.allocations,
        static_cast<unsigned long long>(consumed));
    expect(graph, SearchStatus::found, {8, 8, peak});
    expect(graph, SearchStatus::memoryLimit, {8, 8, peak - 1});
    for (std::uint64_t grant = 0; grant < consumed; ++grant) {
        Tracking local;
        WorkBudget prefix(grant);
        auto cut = query(graph, prefix, limits, local);
        require(finish(*cut).status == SearchStatus::workLimit && cut->report().pathSize == 0
                    && prefix.used() <= grant,
                "every insufficient work prefix refuses the entire path");
        const auto used = prefix.used();
        cut.reset();
        require(local.live == 0 && prefix.used() == used,
                "work-prefix refusal cleans memory without refund");
    }
    for (std::size_t index = 0; index < memory.allocations; ++index) {
        Tracking local;
        local.successfulLimit = index;
        WorkBudget grant(credits);
        auto cut = query(graph, grant, limits, local);
        require(finish(*cut).status == SearchStatus::allocationFailure
                    && cut->report().pathSize == 0,
                "every payload allocation failure remains terminal");
        cut.reset();
        require(local.live == 0, "allocation failure releases query workspace");
    }
    {
        Tracking leftMemory, rightMemory;
        WorkBudget leftWork(credits), rightWork(credits);
        auto left = query(graph, leftWork, limits, leftMemory),
             right = query(graph, rightWork, limits, rightMemory);
        while (left->report().status == SearchStatus::inProgress
               || right->report().status == SearchStatus::inProgress) {
            left->advance(1);
            right->advance(1);
        }
        require(left->report().cost == found.cost && right->report().cost == found.cost
                    && leftWork.used() == rightWork.used(),
                "interleaved queries preserve independent work/results");
        right.reset();
        require(rightMemory.live == 0 && leftMemory.live > 0,
                "retiring one query cannot release another's workspace");
    }
    WorkBudget shared(found.statistics.work * 2 - 1);
    auto ownerA = query(graph, shared);
    auto ownerB = query(graph, shared);
    require(finish(*ownerA).status == SearchStatus::found
                && finish(*ownerB).status == SearchStatus::workLimit,
            "shared grant duplicated between queries");
    WorkBudget overflow(std::numeric_limits<std::uint64_t>::max());
    require(overflow.consume(overflow.limit()) && !overflow.consume(1)
                && overflow.used() == overflow.limit(),
            "work arithmetic overflow");
    Tracking failing;
    failing.refuse = true;
    WorkBudget failingWork(credits);
    auto failure = query(graph, failingWork, limits, failing);
    require(finish(*failure).status == SearchStatus::allocationFailure && failing.live == 0,
            "upstream failure");
    graph.onEvaluate = [](WorkContext& context) {
        try {
            std::pmr::vector<std::byte> scratch(&context.memory);
            scratch.resize(8192);
        } catch (const std::bad_alloc&) {} // hostile callback conceals the quota refusal
    };
    expect(graph, SearchStatus::memoryLimit, {8, 8, 1024});
    graph.onEvaluate = {};
    graph.onEvaluate = [](WorkContext& context) {
        static_cast<void>(context.work.consume(credits));
    };
    expect(graph, SearchStatus::workLimit); // callback ignores failed reservation
    Graph absent(2);
    WorkBudget absentWork(credits);
    auto closed = query(absent, absentWork);
    const auto closedReport = finish(*closed, 99);
    require(closedReport.status == SearchStatus::noPath && absent.exhaustionCalls == 1,
            "closed model exhausts once");
    absent.exhaustionCalls = 0;
    WorkBudget oneLess(closedReport.statistics.work - 1);
    auto limited = query(absent, oneLess);
    require(finish(*limited).status == SearchStatus::workLimit && absent.exhaustionCalls == 0,
            "terminal completeness check needs its own credit");
    absent.exhaustionCalls = 0;
    WorkBudget slicedEmpty(credits);
    auto single = query(absent, slicedEmpty);
    finish(*single);
    require(slicedEmpty.used() == absentWork.used() && absent.exhaustionCalls == 1,
            "slicing does not duplicate terminal checks");
}
void invalidation() {
    for (unsigned fault = 0; fault < 3; ++fault) {
        auto graph = roundedGraph();
        graph.edges[0].pop_back();
        WorkBudget work(credits);
        auto candidate = query(graph, work);
        require(candidate->advance(1).status == SearchStatus::inProgress,
                "incomplete search remains unpublished before failure");
        const auto calls = graph.expansionOrder.size();
        if (fault == 0)
            candidate->cancel();
        if (fault == 1)
            ++graph.version.revision;
        if (fault == 2)
            graph.onExpand = [](WorkContext&) {
                throw std::runtime_error("after provisional goal");
            };
        const auto report = finish(*candidate);
        const SearchStatus expected[]{
            SearchStatus::cancelled, SearchStatus::stale, SearchStatus::callbackFailure};
        require(report.status == expected[fault] && report.cost == 0 && report.pathSize == 0,
                "pending cancellation/revision/callback failure cannot restore old goal");
        if (fault < 2)
            require(graph.expansionOrder.size() == calls,
                    "terminal candidate cannot invoke another source expansion");
    }
    // Nested feature failures must survive both callback boundaries unchanged.
    const std::array nestedStatuses{
        std::pair{SearchSourceStatus::workLimit, SearchStatus::workLimit},
        std::pair{SearchSourceStatus::memoryLimit, SearchStatus::memoryLimit},
        std::pair{SearchSourceStatus::stateLimit, SearchStatus::stateLimit},
        std::pair{SearchSourceStatus::stale, SearchStatus::stale},
        std::pair{SearchSourceStatus::allocationFailure, SearchStatus::allocationFailure},
        std::pair{SearchSourceStatus::callbackFailure, SearchStatus::callbackFailure},
        std::pair{SearchSourceStatus::numericRange, SearchStatus::numericRange}};
    for (const auto [sourceStatus, queryStatus] : nestedStatuses) {
        Graph source(2);
        source.edge(0, 1, 1);
        source.evaluationStatus = sourceStatus;
        expect(source, queryStatus);
        source.evaluationStatus = SearchSourceStatus::ready;
        source.expansionStatus = sourceStatus;
        expect(source, queryStatus);
        Graph incomplete(2);
        incomplete.exhaustedStatus = sourceStatus;
        expect(incomplete, queryStatus);
    }
    Graph graph(2);
    graph.edge(0, 1, 1);
    Graph terminal(2);
    terminal.onExhaustion = [&] { ++terminal.version.revision; };
    expect(terminal, SearchStatus::stale);
    terminal.onExhaustion = {};
    terminal.exhaustedStatus = static_cast<SearchSourceStatus>(255);
    expect(terminal, SearchStatus::invalidSource);
    WorkBudget work(credits);
    auto pending = query(graph, work);
    ++graph.version.revision;
    require(finish(*pending).status == SearchStatus::stale, "stale before advance");
    graph.onEvaluate = [&](WorkContext&) { ++graph.version.revision; };
    expect(graph, SearchStatus::stale);
    graph.onEvaluate = {};
    graph.onExpand = [&](WorkContext&) { ++graph.version.revision; };
    expect(graph, SearchStatus::stale);
    graph.onExpand = {};
    graph.expansionStatus = SearchSourceStatus::missingData;
    expect(graph, SearchStatus::missingData);
    graph.expansionStatus = SearchSourceStatus::ready;
    graph.evaluationStatus = SearchSourceStatus::unsupported;
    expect(graph, SearchStatus::unsupported);
    graph.evaluationStatus = SearchSourceStatus::ready;
    for (double bad :
         {-1., std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
        graph.edges[0][0].cost = bad;
        expect(graph, SearchStatus::invalidSource);
        graph.edges[0][0].cost = 1;
        graph.heuristic[0] = bad;
        expect(graph, SearchStatus::invalidSource);
        graph.heuristic[0] = 0;
    }
    graph.heuristic[1] = 1;
    expect(graph, SearchStatus::invalidSource);
    graph.heuristic[1] = 0;
    graph.onExpand = [](WorkContext&) { throw std::runtime_error("host refusal"); };
    expect(graph, SearchStatus::callbackFailure);
    graph.onExpand = {};
    WorkBudget cancelWork(credits);
    auto cancelled = query(graph, cancelWork);
    graph.onExpand = [&](WorkContext&) { cancelled->cancel(); };
    require(finish(*cancelled).status == SearchStatus::cancelled, "cancel within callback");
    graph.onExpand = {};
    WorkBudget nestedWork(credits);
    auto nested = query(graph, nestedWork);
    graph.onExpand = [&](WorkContext&) { static_cast<void>(nested->advance(1)); };
    require(finish(*nested).status == SearchStatus::invalidSource, "reentrant advance");
    graph.onExpand = {};
    WorkBudget lateWork(credits);
    auto completed = query(graph, lateWork);
    finish(*completed);
    ++graph.version.revision;
    std::array<SearchPathStep, 2> output{};
    require(completed->copyPath(output) == SearchCopyStatus::stale
                && output[1].state == SearchState{},
            "stale result copied");
    Graph huge(3);
    huge.edge(0, 1, std::numeric_limits<double>::max());
    huge.edge(1, 2, std::numeric_limits<double>::max());
    expect(huge, SearchStatus::numericRange);
}
void composition() {
    Graph graph(1);
    WorkBudget work(credits);
    SearchRegistry registry;
    auto absent =
        registry.create("missing", graph, {0}, work, limits, *std::pmr::new_delete_resource());
    require(absent.status == SearchCreationStatus::unknownStrategy && !absent.query,
            "unknown strategy fallback");
    const SearchFactory empty;
    require(!registry.add("", empty) && !registry.add("bad", empty), "invalid registration");
    SearchFactory throwing =
        [](SearchSpace&, SearchState, WorkBudget&, SearchLimits, std::pmr::memory_resource&)
        -> std::unique_ptr<SearchQuery> { throw std::runtime_error("factory"); };
    require(registry.add("test.throw", throwing) && !registry.add("test.throw", throwing),
            "registration replacement");
    auto failure =
        registry.create("test.throw", graph, {0}, work, limits, *std::pmr::new_delete_resource());
    require(failure.status == SearchCreationStatus::callbackFailure && !failure.query,
            "factory exception");
    require(
        registry.add(
            "test.null",
            [](SearchSpace&, SearchState, WorkBudget&, SearchLimits, std::pmr::memory_resource&) {
                return std::unique_ptr<SearchQuery>{};
            }),
        "null factory registration");
    require(registry.create("test.null", graph, {0}, work, limits, *std::pmr::new_delete_resource())
                    .status
                == SearchCreationStatus::invalidFactory,
            "null factory accepted");
    bool selected{};
    require(
        registry.add("test.alias",
                     [&](SearchSpace& source,
                         SearchState start,
                         WorkBudget& budget,
                         SearchLimits cap,
                         std::pmr::memory_resource& upstream) {
                         selected = true;
                         SearchRegistry local;
                         return std::move(
                             local.create(algorithm, source, start, budget, cap, upstream).query);
                     }),
        "extension registration");
    auto extension =
        registry.create("test.alias", graph, {0}, work, limits, *std::pmr::new_delete_resource());
    require(selected && extension.status == SearchCreationStatus::ready
                && finish(*extension.query).status == SearchStatus::found,
            "extension selection");
    Chain source;
    source.goal = 4;
    Tracking memory;
    WorkBudget lifetime(credits);
    require(lifetime.consume(7), "prior owner charge");
    auto retained = query(source, lifetime, limits, memory);
    require(retained->advance(0).statistics.work == 7 && memory.live == 0,
            "zero slice allocated/work reset");
    const auto result = finish(*retained);
    require(result.status == SearchStatus::found && result.statistics.controlBytes > 0,
            "query contract");
    std::array<SearchPathStep, 5> copied;
    require(retained->copyPath(copied) == SearchCopyStatus::copied, "owned output");
    retained.reset();
    require(memory.live == 0 && copied.back().cost == 4, "query/result ownership");
}
struct PrefixPolicy final : SearchPrefixSelector {
    std::vector<std::optional<double>> scores;
    std::optional<SearchState> rejected;
    std::function<void()> callback;
    std::size_t evaluated{}, checked{};
    SearchPrefixScore score(SearchState state, WorkContext&) override {
        ++evaluated;
        if (callback)
            callback();
        return {SearchSourceStatus::ready, scores.at(state.value)};
    }
    SearchPrefixAdmission admit(SearchState state, WorkContext&) override {
        ++checked;
        return {SearchSourceStatus::ready, rejected != state};
    }
};
void prefixSelection() {
    Graph graph(6);
    const auto scale = std::ldexp(1., 53);
    graph.edge(0, 1, scale);
    graph.edge(1, 2, 1);
    graph.edge(0, 3, scale);
    graph.edge(3, 4, 0);
    graph.edge(4, 3, 0);
    WorkBudget work(credits);
    auto search = query(graph, work);
    require(finish(*search).status == SearchStatus::noPath, "complete goal is unreachable");
    PrefixPolicy policy;
    policy.scores = {0, {}, 0, 1, 0, {}};
    auto chosen = search->selectPrefix(policy);
    require(chosen.status == SearchSourceStatus::ready && chosen.terminal == SearchState{4}
                && chosen.pathSize == 3 && chosen.cost == scale && policy.evaluated == 4,
            "exact tied-score path selection ignores root and unavailable goal");
    std::array<SearchPathStep, 3> path{};
    require(search->copyPrefix(path) == SearchCopyStatus::copied && path[0].state == SearchState{0}
                && path[1].state == SearchState{3} && path[2].state == SearchState{4}
                && path[2].action == SearchAction{304}
                && search->report().status == SearchStatus::noPath
                && search->copyPath(path) == SearchCopyStatus::notReady,
            "prefix retains original actions and does not change exact goal status");
    policy.rejected = SearchState{4};
    chosen = search->selectPrefix(policy);
    require(chosen.terminal == SearchState{2}, "physical admission may reject the leading score");
    policy.scores[1] = 0;
    policy.scores[3] = 0;
    chosen = search->selectPrefix(policy);
    require(chosen.terminal == SearchState{1}, "true score and cost ties use stable state ID");
}
void prefixAvailability() {
    Graph graph(3);
    graph.edge(0, 1, 1);
    PrefixPolicy policy;
    policy.scores = {{}, 1, {}};
    for (const bool complete : {false, true}) {
        graph.exhaustedStatus = SearchSourceStatus::missingData;
        if (complete)
            graph.edge(1, 2, 1);
        WorkBudget work(credits);
        auto search = query(graph, work);
        require(search->selectPrefix(policy).status == SearchSourceStatus::unsupported,
                "a planning query does not expose a prefix");
        const auto result = finish(*search);
        const auto prefix = search->selectPrefix(policy);
        if (complete)
            require(result.status == SearchStatus::found
                        && prefix.status == SearchSourceStatus::unsupported,
                    "a complete route wins even in a partly known world");
        else {
            require(result.status == SearchStatus::missingData && prefix.terminal == SearchState{1},
                    "exhaustion with unavailable coverage exposes a known prefix");
            ++graph.version.revision;
            std::array<SearchPathStep, 2> output{};
            require(search->copyPrefix(output) == SearchCopyStatus::stale,
                    "a stale prefix is not copied");
        }
    }
    graph.expansionStatus = SearchSourceStatus::missingData;
    WorkBudget work(credits);
    auto stopped = query(graph, work);
    require(finish(*stopped).status == SearchStatus::missingData
                && stopped->selectPrefix(policy).status == SearchSourceStatus::unsupported,
            "a mid-expansion refusal is distinct from known frontier exhaustion");
}
void prefixResources() {
    Graph graph(3);
    graph.edge(0, 1, 1);
    PrefixPolicy policy;
    policy.scores = {{}, 1, {}};
    WorkBudget measure(credits);
    auto search = query(graph, measure);
    require(finish(*search).status == SearchStatus::noPath, "reference search exhausts");
    const auto baseline = measure.used();
    const auto selected = search->selectPrefix(policy);
    require(selected.pathSize == 2 && measure.used() > baseline,
            "selection spends original credit");
    const auto beforeCopy = measure.used();
    WorkBudget tooShort(beforeCopy + selected.pathSize - 1);
    auto limited = query(graph, tooShort);
    require(finish(*limited).status == SearchStatus::noPath
                && limited->selectPrefix(policy).terminal == SearchState{1},
            "same terminal can be selected before the copy limit");
    std::array<SearchPathStep, 2> path{{{{98}, {}, 1}, {{99}, {}, 2}}};
    require(limited->copyPrefix(std::span(path).first(1)) == SearchCopyStatus::bufferTooSmall
                && limited->copyPrefix(path) == SearchCopyStatus::workLimit
                && path[0].state == SearchState{98} && path[1].state == SearchState{99},
            "short buffer and insufficient credit both leave all output intact");
    policy.callback = [&] { static_cast<void>(search->advance(1)); };
    require(search->selectPrefix(policy).status == SearchSourceStatus::invalid
                && search->copyPrefix(path) == SearchCopyStatus::notReady,
            "reentry invalidates the selection and prior copy");
}
void prefixCoverageGap() {
    Graph graph(5);
    graph.edge(0, 1, 1);
    graph.edge(1, 4, 1);
    graph.edge(0, 2, 2);
    graph.incomplete = SearchState{1};
    PrefixPolicy policy;
    policy.scores = {{}, 1, 2, {}, 0};
    WorkBudget strictWork(credits);
    auto strict = query(graph, strictWork);
    require(finish(*strict).status == SearchStatus::missingData
                && strict->selectPrefix(policy).status == SearchSourceStatus::unsupported,
            "ordinary search keeps an early missingData refusal");
    graph.skipMissing = true;
    WorkBudget boundedWork(credits);
    auto bounded = query(graph, boundedWork);
    const auto stopped = finish(*bounded);
    require(stopped.status == SearchStatus::missingData && stopped.incompleteCoverage
                && stopped.statistics.states == 3
                && bounded->selectPrefix(policy).terminal == SearchState{1},
            "refused expansion discards its provisional edge and retains its reachable parent");

    graph.edge(2, 3, 1);
    graph.edge(3, 4, 2);
    WorkBudget alternativeWork(credits);
    auto alternative = query(graph, alternativeWork);
    const auto exactGoal = finish(*alternative);
    require(exactGoal.status == SearchStatus::found && exactGoal.incompleteCoverage
                && exactGoal.cost == 5 && exactGoal.pathSize == 4,
            "complete known detour reaches the goal with the coverage gap reported");
    graph.incomplete.reset();
    graph.unavailable = SearchState{1};
    WorkBudget absentWork(credits);
    auto absent = query(graph, absentWork);
    const auto alternate = finish(*absent);
    require(alternate.status == SearchStatus::found && alternate.incompleteCoverage
                && alternate.cost == exactGoal.cost && alternate.statistics.states == 4,
            "unavailable successor creates no state or parent link");
    graph.unavailable = SearchState{0};
    WorkBudget rootWork(credits);
    auto root = query(graph, rootWork);
    require(finish(*root).status == SearchStatus::missingData
                && root->selectPrefix(policy).status == SearchSourceStatus::unsupported,
            "an unavailable origin yields no prefix");
    graph.unavailable.reset();
    graph.expansionStatus = SearchSourceStatus::workLimit;
    WorkBudget refusedWork(credits);
    auto refused = query(graph, refusedWork);
    require(finish(*refused).status == SearchStatus::workLimit
                && refused->selectPrefix(policy).status == SearchSourceStatus::unsupported,
            "coverage opt-in does not relax a source resource refusal");
}
} // namespace
int main(int argc, char** argv) {
    if (argc == 3 && std::string_view(argv[2]) == "dijkstra")
        algorithm = searchAlgorithms::dijkstra;
    else if (argc != 2)
        return 2;
    const std::array cases{std::pair{"paths", &paths},
                           std::pair{"identities", &identities},
                           std::pair{"resources", &resources},
                           std::pair{"invalidation", &invalidation},
                           std::pair{"prefix-selection", &prefixSelection},
                           std::pair{"prefix-availability", &prefixAvailability},
                           std::pair{"prefix-resources", &prefixResources},
                           std::pair{"prefix-coverage-gap", &prefixCoverageGap},
                           std::pair{"composition", &composition}};
    try {
        for (const auto& [name, test] : cases)
            if (std::string_view(argv[1]) == name) {
                test();
                std::printf(
                    "PASS %.*s %s\n", static_cast<int>(algorithm.size()), algorithm.data(), name);
                return 0;
            }
        return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
