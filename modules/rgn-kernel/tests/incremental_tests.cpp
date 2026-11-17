// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/incremental_search.h>
#include <rgn/planning/destination_field.h>
#include <rgn/planning/destination_ranking.h>
#include "support/tracking_resource.h"
#include "support/cost_oracle.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
using Memory = rgn_tests::TrackingResource;
constexpr std::uint64_t credits = 10000000;
constexpr IncrementalSearchLimits limits{512, 512, 1 << 20, 1 << 20, 512};
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
struct Graph final : RevisableSearchGraph {
    SourceRevision version{300, 1};
    std::uint64_t requestDomain{901};
    std::vector<SearchState> ids;
    std::vector<bool> live;
    std::vector<double> bounds;
    std::vector<SearchArc> edges;
    mutable bool inside{};
    mutable std::uint64_t calls{};
    bool ignoreStop{}, wrongDirection{}, duplicates{};
    std::uint64_t serial{10};
    SearchSourceStatus presenceStatus{SearchSourceStatus::ready},
        arcStatus{SearchSourceStatus::ready}, boundStatus{SearchSourceStatus::ready},
        complete{SearchSourceStatus::ready};
    std::function<void(WorkContext&)> onPresence, onArcs, onBound;
    std::function<void()> onExhaustion, onDestroy;
    explicit Graph(std::size_t n) : live(n, true), bounds(n) {
        for (std::size_t i = 0; i < n; ++i)
            ids.push_back({i ? i * 13 : 0});
    }
    ~Graph() override {
        if (onDestroy)
            onDestroy();
    }
    std::size_t index(SearchState state) const {
        return static_cast<std::size_t>(std::find(ids.begin(), ids.end(), state) - ids.begin());
    }
    void edge(std::size_t from, std::size_t to, std::optional<double> cost) {
        const auto old = std::find_if(edges.begin(), edges.end(), [&](auto& e) {
            return e.from == ids[from] && e.target == ids[to];
        });
        if (old != edges.end()) {
            if (cost)
                old->cost = *cost;
            else
                edges.erase(old);
        } else if (cost)
            edges.push_back({ids[from], ids[to], {serial++}, *cost, 0});
    }
    struct Leave {
        bool& value;
        ~Leave() {
            value = false;
        }
    };
    SourceRevision revision() const noexcept override {
        return version;
    }
    SearchPresence presence(SearchState state, WorkContext& c) const override {
        require(!inside, "graph callbacks nested");
        inside = true;
        Leave leave{inside};
        ++calls;
        if (onPresence)
            onPresence(c);
        const auto i = index(state);
        return {presenceStatus, i < live.size() && live[i]};
    }
    SearchBound estimate(SearchState from, SearchState to, WorkContext& c) const override {
        require(!inside, "graph callbacks nested");
        inside = true;
        Leave leave{inside};
        ++calls;
        if (onBound)
            onBound(c);
        const auto i = index(from);
        return {boundStatus, i < bounds.size() && to == ids.back() ? bounds[i] : 0};
    }
    SearchSourceStatus arcs(SearchState state,
                            SearchAdjacency direction,
                            SearchArcSink& sink,
                            WorkContext& c) const override {
        require(!inside, "graph callbacks nested");
        inside = true;
        Leave leave{inside};
        ++calls;
        if (onArcs)
            onArcs(c);
        for (auto edge : edges) {
            if (!c.work.consume(1))
                return SearchSourceStatus::workLimit;
            if (!live[index(edge.from)] || !live[index(edge.target)]
                || (direction == SearchAdjacency::outgoing ? edge.from : edge.target) != state)
                continue;
            if (wrongDirection)
                std::swap(edge.from, edge.target);
            const auto accepted = sink.offer(edge);
            if (!accepted && !ignoreStop)
                break;
            if (duplicates && !sink.offer(edge) && !ignoreStop)
                break;
        }
        return arcStatus;
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        if (onExhaustion)
            onExhaustion();
        return complete;
    }
};
IncrementalSearchRequest request(const Graph& graph) {
    return {graph.ids.front(), graph.ids.back(), {graph.requestDomain, graph.version.revision}};
}
std::unique_ptr<IncrementalSearchSession> create(std::shared_ptr<const Graph> graph,
                                                 WorkBudget& work,
                                                 Memory& memory,
                                                 IncrementalSearchLimits caps = limits) {
    IncrementalSearchRegistry registry;
    auto result =
        registry.create(searchAlgorithms::lpaStar, graph, request(*graph), caps, work, memory);
    require(result.status == IncrementalCreationStatus::ready && result.session, "LPA* creation");
    return std::move(result.session);
}
IncrementalSearchReport finish(IncrementalSearchSession& session, std::uint64_t slice = 1) {
    for (unsigned i = 0; i < 10000; ++i) {
        auto report = session.advance(slice);
        if (report.search.status != SearchStatus::inProgress)
            return report;
    }
    throw std::runtime_error("finite contract did not terminate");
}
SearchChangeSet changes(const Graph& from, const Graph& to, std::span<const SearchState> dirty) {
    WorkBudget work(credits);
    auto made = SearchChangeSetBuilder().states(dirty).build(
        from.version, to.version, {512, 1 << 20}, work, *std::pmr::new_delete_resource());
    require(bool(made.changes), "complete immutable batch");
    return *made.changes;
}
using Distance = std::pair<rgn_tests::CostOracle, std::uint64_t>;
Distance oracle(const Graph& graph) {
    std::vector<Distance> d(graph.ids.size());
    d[0] = {0, 0};
    for (std::size_t pass = 1; pass < d.size(); ++pass) {
        const auto old = d;
        for (const auto& e : graph.edges) {
            const auto from = graph.index(e.from), to = graph.index(e.target);
            if (!graph.live[from] || !graph.live[to] || !old[from].first.finite())
                continue;
            d[to] = std::min(d[to], Distance{old[from].first + e.cost, old[from].second + 1});
        }
    }
    return d.back();
}
void verify(IncrementalSearchSession& session, const Graph& graph, std::uint64_t slice = 1) {
    const auto expected = oracle(graph);
    const auto report = finish(session, slice);
    if (report.search.status != SearchStatus::found && report.search.status != SearchStatus::noPath)
        std::fprintf(stderr,
                     "incremental failure status=%d episode=%llu nodes=%zu queue=%zu work=%llu\n",
                     int(report.search.status),
                     static_cast<unsigned long long>(report.episode),
                     report.search.statistics.states,
                     report.search.statistics.queued,
                     static_cast<unsigned long long>(report.search.statistics.work));
    require(expected.first.finite() ? report.search.status == SearchStatus::found
                                          && report.search.cost == expected.first.rounded()
                                    : report.search.status == SearchStatus::noPath,
            "fresh exact Bellman-Ford cost/status agreement");
    if (report.search.status == SearchStatus::found) {
        std::vector<SearchPathStep> path(report.search.pathSize);
        require(session.copyPath(path) == SearchCopyStatus::copied, "complete copied path");
        require(path.front().state == graph.ids.front() && !path.front().action
                    && path.front().cost == 0 && path.back().state == graph.ids.back(),
                "canonical endpoints and root");
        rgn_tests::CostOracle cost(0);
        for (std::size_t i = 1; i < path.size(); ++i) {
            auto edge = std::find_if(graph.edges.begin(), graph.edges.end(), [&](auto& e) {
                return e.from == path[i - 1].state && e.target == path[i].state
                       && path[i].action == e.action;
            });
            require(edge != graph.edges.end(),
                    "copied action exists in current original direction");
            cost = cost + edge->cost;
            require(cost.rounded() == path[i].cost, "prefix rounded from exact actions");
        }
        require(cost == expected.first && cost.rounded() == report.search.cost
                    && path.size() - 1 == expected.second,
                "exact cost/hops match independent oracle");
    }
}
std::shared_ptr<Graph> line(std::size_t size = 3) {
    auto graph = std::make_shared<Graph>(size);
    for (std::size_t i = 1; i < size; ++i)
        graph->edge(i - 1, i, 1);
    return graph;
}
std::shared_ptr<Graph> informedGraph(int exponent = 0, unsigned plateauEdges = 2) {
    auto graph = std::make_shared<Graph>(plateauEdges + 3);
    const auto scale = std::ldexp(1., exponent), halfUlp = std::ldexp(1., exponent - 53),
               ulp = halfUlp * 2;
    graph->edge(0, 1, scale * .5);
    graph->edge(1, 2, scale * .5);
    for (unsigned i = 0; i < plateauEdges; ++i)
        graph->edge(i + 2, i + 3, halfUlp);
    graph->edge(0, graph->ids.size() - 1, scale + ulp);
    graph->bounds[1] = scale * .5 + plateauEdges * halfUlp;
    for (std::size_t i = 2; i < graph->ids.size(); ++i)
        graph->bounds[i] = (graph->ids.size() - 1 - i) * halfUlp;
    return graph;
}
void informedRepairs() {
    std::mt19937 random(20261105);
    std::size_t episodes{};
    for (int exponent : {-1021, -500, 0, 500, 1000})
        for (unsigned trial = 0; trial < 4; ++trial) {
            Memory memory;
            auto graph = informedGraph(exponent);
            const auto scale = std::ldexp(1., exponent), tiny = std::ldexp(1., exponent - 53);
            auto work = std::make_unique<WorkBudget>(credits);
            auto session = create(graph, *work, memory);
            verify(*session, *graph, 1);
            ++episodes;
            for (unsigned edit = 0; edit < 24; ++edit) {
                auto next = std::make_shared<Graph>(*graph);
                ++next->version.revision;
                const auto from = random() % next->ids.size(), to = random() % next->ids.size();
                const auto difference = std::max(0., next->bounds[from] - next->bounds[to]);
                const double extras[]{0, tiny, scale, scale * .5};
                const auto extra = extras[random() % 4];
                // Rounding DOWN a tiny addition must not invalidate a REAL bound.
                // max returns the original representable difference or a larger
                // extra, without rounding a sum of them below that difference.
                next->edge(from,
                           to,
                           random() % 4 ? std::optional(std::max(difference, extra))
                                        : std::nullopt);
                auto batch = changes(*graph, *next, next->ids);
                auto nextWork = std::make_unique<WorkBudget>(credits);
                require(session->update(next, batch, request(*next), *nextWork).accepted(),
                        "informed rounded repair accepted");
                work = std::move(nextWork);
                graph = next;
                verify(*session, *graph, edit % 3 + 1);
                ++episodes;
            }
        }
    std::printf("informed rounded repair oracle episodes=%zu\n", episodes);
}
void repair() {
    informedRepairs();
    {
        Memory memory;
        WorkBudget work(credits);
        auto graph = line(1);
        auto session = create(graph, work, memory);
        verify(*session, *graph);
        require(session->report().search.pathSize == 1 && session->report().search.cost == 0,
                "equal anchors need only the root");
    }
    {
        Memory memory;
        auto graph = std::make_shared<Graph>(4);
        graph->edge(0, 1, 1);
        graph->edge(1, 2, 0);
        graph->edge(2, 1, 0);
        graph->edge(2, 3, 1);
        auto work = std::make_unique<WorkBudget>(credits);
        auto session = create(graph, *work, memory);
        verify(*session, *graph);
        for (bool connected : {false, true, false, true}) {
            auto next = std::make_shared<Graph>(*graph);
            ++next->version.revision;
            next->edge(0, 1, connected ? std::optional(1.) : std::nullopt);
            auto batch = changes(*graph, *next, next->ids);
            auto nextWork = std::make_unique<WorkBudget>(credits);
            require(session->update(next, batch, request(*next), *nextWork).accepted(),
                    "zero cycle update accepted");
            work = std::move(nextWork);
            graph = next;
            verify(*session, *graph);
        }
    }
    std::mt19937 random(20261104);
    std::size_t episodes{};
    for (unsigned trial = 0; trial < 32; ++trial) {
        Memory memory;
        auto graph = std::make_shared<Graph>(trial % 6 + 3);
        for (std::size_t a = 0; a < graph->ids.size(); ++a)
            for (std::size_t b = 0; b < graph->ids.size(); ++b)
                if (random() % 4 == 0)
                    graph->edge(a, b, double(random() % 4));
        auto work = std::make_unique<WorkBudget>(credits);
        auto session = create(graph, *work, memory);
        verify(*session, *graph);
        ++episodes;
        for (unsigned edit = 0; edit < 64; ++edit) {
            auto next = std::make_shared<Graph>(*graph);
            ++next->version.revision;
            std::vector<SearchState> dirty;
            for (unsigned e = 0; e < 1 + random() % 4; ++e) {
                const auto a = random() % next->ids.size(), b = random() % next->ids.size();
                next->edge(a, b, random() % 4 ? std::optional(double(random() % 4)) : std::nullopt);
                dirty.push_back(next->ids[a]);
                dirty.push_back(next->ids[b]);
            }
            auto batch = changes(*graph, *next, dirty);
            auto nextWork = std::make_unique<WorkBudget>(credits);
            require(session->update(next, batch, request(*next), *nextWork).accepted(),
                    "random complete update accepted");
            work = std::move(nextWork);
            graph = next;
            verify(*session, *graph, edit % 3 + 1);
            ++episodes;
        }
        session.reset();
        require(memory.live == 0, "all random session workspace retired");
    }
    {
        Memory memory;
        auto graph = line(6);
        for (unsigned i = 0; i < 6; ++i)
            graph->bounds[i] = 5 - i;
        auto work = std::make_unique<WorkBudget>(credits);
        auto session = create(graph, *work, memory);
        verify(*session, *graph);
        for (double cost : {5., 1., 3., 1.}) {
            auto next = std::make_shared<Graph>(*graph);
            ++next->version.revision;
            next->edge(2, 3, cost);
            auto batch = changes(*graph, *next, next->ids);
            auto nextWork = std::make_unique<WorkBudget>(credits);
            require(session->update(next, batch, request(*next), *nextWork).accepted(),
                    "consistent nonzero-bound repair");
            graph = next;
            work = std::move(nextWork);
            verify(*session, *graph);
        }
    }
    {
        Memory memory;
        auto graph = std::make_shared<Graph>(80);
        graph->edge(0, 79, 10);
        for (unsigned i = 1; i < 79; ++i) {
            graph->edge(0, i, i + 1);
            graph->edge(i, 79, 200 - i);
        }
        auto work = std::make_unique<WorkBudget>(credits);
        auto session = create(graph, *work, memory);
        verify(*session, *graph);
        require(session->report().search.statistics.queued > 32,
                "large retained frontier survives found");
        for (unsigned edit = 0; edit < 3; ++edit) {
            auto next = std::make_shared<Graph>(*graph);
            ++next->version.revision;
            if (edit == 0) {
                next->edge(0, 70, 0);
                next->edge(70, 79, 0);
            } else if (edit == 1) {
                next->edge(0, 70, 50);
                next->edge(70, 79, 50);
            } else
                next->edge(0, 79, 1000);
            const std::array<SearchState, 3> dirty{next->ids[0], next->ids[70], next->ids[79]};
            auto batch = changes(*graph, *next, dirty);
            auto nextWork = std::make_unique<WorkBudget>(credits);
            require(session->update(next, batch, request(*next), *nextWork).accepted(),
                    "large indexed-heap update");
            graph = next;
            work = std::move(nextWork);
            verify(*session, *graph, edit + 1);
        }
        require(session->report().search.statistics.states > 32,
                "record growth/rehash keeps indexed parents and queue valid");
    }
    // Exact scalar objective, then hops; rounded display is never an ordering key.
    const double costs[]{0, .1, .2, std::nextafter(1., 2.), 1e-20, 1e20, std::ldexp(1., 100)};
    std::size_t floatingEpisodes{};
    for (unsigned trial = 0; trial < 16; ++trial) {
        Memory memory;
        auto graph = std::make_shared<Graph>(trial % 5 + 4);
        for (std::size_t a = 0; a < graph->ids.size(); ++a)
            for (std::size_t b = 0; b < graph->ids.size(); ++b)
                if (random() % 3 == 0)
                    graph->edge(a, b, costs[random() % 7]);
        auto work = std::make_unique<WorkBudget>(credits);
        auto session = create(graph, *work, memory);
        verify(*session, *graph, 2);
        ++floatingEpisodes;
        for (unsigned edit = 0; edit < 32; ++edit) {
            auto next = std::make_shared<Graph>(*graph);
            ++next->version.revision;
            const auto from = random() % next->ids.size(), to = random() % next->ids.size();
            next->edge(from, to, random() % 3 ? std::optional(costs[random() % 7]) : std::nullopt);
            auto batch = changes(*graph, *next, next->ids);
            auto nextWork = std::make_unique<WorkBudget>(credits);
            require(session->update(next, batch, request(*next), *nextWork).accepted(),
                    "floating scalar repair update");
            work = std::move(nextWork);
            graph = next;
            verify(*session, *graph, 2);
            ++floatingEpisodes;
        }
    }
    std::printf(
        "incremental native oracle integer_episodes=%zu floating_scalar_episodes=%zu plus zero-cycle, informed-bound and large-frontier changes\n",
        episodes,
        floatingEpisodes);
}
void updates() {
    Memory memory;
    auto graph = line();
    WorkBudget work(credits);
    auto session = create(graph, work, memory);
    verify(*session, *graph);
    auto next = std::make_shared<Graph>(*graph);
    ++next->version.revision;
    next->edge(1, 2, 4);
    auto batch = changes(*graph, *next, next->ids);
    WorkBudget repairWork(credits);
    auto wrong = request(*next);
    wrong.initial = next->ids[1];
    const auto before = session->report();
    const auto resident = memory.live;
    require(session->update(next, batch, wrong, repairWork).status
                    == IncrementalUpdateStatus::requiresRestart
                && repairWork.used() == 0,
            "moving LPA* anchors is explicit restart, never hidden rebuild");
    auto epoch = std::make_shared<Graph>(*next);
    epoch->version.identity++;
    require(session->update(epoch, batch, request(*epoch), repairWork).status
                == IncrementalUpdateStatus::requiresRestart,
            "remesh domain cannot silently reuse IDs");
    require(session->update(next, batch, request(*graph), repairWork).status
                == IncrementalUpdateStatus::invalidUpdate,
            "composite request revision must advance");
    require(session->report().graph == before.graph
                && session->report().search.cost == before.search.cost && memory.live == resident,
            "preflight metadata refusals preserve old data");
    const auto accepted = session->update(next, batch, request(*next), repairWork);
    require(accepted.accepted() && session->report().episode == 2,
            "explicit new grant starts exactly one episode");
    require(session->copyPath({}) == SearchCopyStatus::notReady
                && session->report().search.pathSize == 0,
            "acceptance invalidates previous publication");
    require(session->update(next, batch, request(*next), repairWork).status
                == IncrementalUpdateStatus::busy,
            "no hidden update queue while repairing");
    verify(*session, *next);
    const auto firstCost = session->report().search.cost;
    auto removed = std::make_shared<Graph>(*next);
    ++removed->version.revision;
    removed->live[1] = false;
    auto removal = changes(*next, *removed, removed->ids);
    WorkBudget removalWork(credits);
    require(session->update(removed, removal, request(*removed), removalWork).accepted(),
            "explicit absent vertex update");
    verify(*session, *removed);
    require(firstCost == 5 && session->report().search.status == SearchStatus::noPath,
            "deleted non-endpoint breaks route without retained false cost");
    WorkBudget replay(credits);
    require(session->update(next, removal, request(*next), replay).status
                    == IncrementalUpdateStatus::invalidUpdate
                && replay.used() == 0,
            "replay cannot purchase a new episode");
    const auto total = session->report().totalWork;
    session->cancel();
    require(session->update(next, removal, request(*next), replay).status
                    == IncrementalUpdateStatus::terminal
                && session->report().totalWork == total,
            "cancelled session cannot resume");
}
void informedResources() {
    auto graph = informedGraph();
    Memory memory;
    WorkBudget work(credits);
    auto measured = create(graph, work, memory);
    const auto report = finish(*measured);
    require(report.search.status == SearchStatus::found
                && report.search.cost == oracle(*graph).first.rounded(),
            "informed exact resource baseline");
    const auto needed = work.used(), allocations = memory.allocations;
    measured.reset();
    require(memory.live == 0, "informed baseline releases payload");
    for (std::uint64_t n = 0; n < needed; ++n) {
        Memory local;
        WorkBudget cut(n);
        auto limited = create(graph, cut, local);
        require(finish(*limited).search.status == SearchStatus::workLimit && cut.used() <= n,
                "every informed work prefix, including completion scan, refuses whole output");
        const auto spent = cut.used();
        require(limited->advance(1).search.status == SearchStatus::workLimit && cut.used() == spent,
                "refused completion cannot restart its grant");
        limited.reset();
        require(local.live == 0, "informed work failure cleanup");
    }
    for (std::size_t n = 0; n < allocations; ++n) {
        Memory local;
        local.successfulLimit = n;
        WorkBudget grant(credits);
        auto limited = create(graph, grant, local);
        require(finish(*limited).search.status == SearchStatus::allocationFailure,
                "informed allocation refusal cannot publish partial route");
        limited.reset();
        require(local.live == 0, "informed allocation failure cleanup");
    }
    {
        Memory local;
        WorkBudget exact(needed);
        auto limited = create(graph, exact, local);
        require(finish(*limited).search.status == SearchStatus::found && exact.used() == needed,
                "informed exact grant covers completion scan");
    }
    for (bool below : {false, true}) {
        auto caps = limits;
        caps.maximumRetainedBytes = report.search.statistics.peakBytes - (below ? 1 : 0);
        caps.maximumScratchBytes = report.peakScratchBytes;
        Memory local;
        WorkBudget grant(credits);
        auto limited = create(graph, grant, local, caps);
        require(finish(*limited).search.status
                    == (below ? SearchStatus::memoryLimit : SearchStatus::found),
                "informed scan adds no unreported retained buffer");
    }
    std::printf(
        "informed probe work=%llu allocations=%zu retained_peak=%zu scratch_peak=%zu control=%zu\n",
        static_cast<unsigned long long>(needed),
        allocations,
        report.search.statistics.peakBytes,
        report.peakScratchBytes,
        report.search.statistics.controlBytes);
}
void resources() {
    informedResources();
    auto graph = line();
    Memory memory;
    WorkBudget work(credits);
    auto session = create(graph, work, memory);
    const auto report = finish(*session, 99);
    require(report.search.status == SearchStatus::found, "resource baseline");
    const auto used = report.search.statistics.work, allocations = memory.allocations;
    const auto retained = report.search.statistics.peakBytes, scratch = report.peakScratchBytes;
    session.reset();
    require(memory.live == 0, "resource baseline cleanup");
    for (std::uint64_t grant = 0; grant < used; ++grant) {
        Memory local;
        WorkBudget cut(grant);
        auto limited = create(graph, cut, local);
        require(finish(*limited).search.status == SearchStatus::workLimit && cut.used() <= grant,
                "every incomplete work prefix refuses the whole result");
        limited.reset();
        require(local.live == 0, "prefix refusal cleanup");
    }
    for (std::size_t index = 0; index < allocations; ++index) {
        Memory local;
        local.successfulLimit = index;
        WorkBudget grant(credits);
        auto limited = create(graph, grant, local);
        require(finish(*limited).search.status == SearchStatus::allocationFailure,
                "every payload/scratch allocation refusal propagated");
        limited.reset();
        require(local.live == 0, "allocation refusal cleanup");
    }
    for (unsigned cap = 0; cap < 5; ++cap) {
        auto bounded = limits;
        if (cap == 0)
            bounded.maximumStates = 1;
        else if (cap == 1)
            bounded.maximumQueuedEntries = 0;
        else if (cap == 2)
            bounded.maximumRetainedBytes = retained - 1;
        else if (cap == 3)
            bounded.maximumScratchBytes = scratch - 1;
        else {
            bounded.maximumRetainedBytes = retained;
            bounded.maximumScratchBytes = scratch;
        }
        Memory local;
        WorkBudget grant(credits);
        auto limited = create(graph, grant, local, bounded);
        const auto result = finish(*limited);
        require(result.search.status
                    == (cap == 0   ? SearchStatus::stateLimit
                        : cap == 1 ? SearchStatus::frontierLimit
                        : cap == 4 ? SearchStatus::found
                                   : SearchStatus::memoryLimit),
                "public exact/insufficient state, queue and memory caps");
    }
    {
        Memory local;
        WorkBudget exact(used);
        auto limited = create(graph, exact, local);
        require(finish(*limited).search.status == SearchStatus::found, "exact initial grant");
        std::vector<SearchPathStep> output(3, SearchPathStep{{999}, {}, -1});
        require(limited->copyPath(output) == SearchCopyStatus::workLimit && output[0].cost == -1,
                "copy cannot renew exhausted grant or partially write");
        WorkBudget larger(credits);
        auto next = std::make_shared<Graph>(*graph);
        ++next->version.revision;
        auto batch = changes(*graph, *next, next->ids);
        require(limited->update(next, batch, request(*next), larger).status
                        == IncrementalUpdateStatus::terminal
                    && larger.used() == 0,
                "work-failed session cannot retry under another grant");
    }
    auto next = std::make_shared<Graph>(*graph);
    ++next->version.revision;
    next->edge(1, 2, 2);
    auto batch = changes(*graph, *next, next->ids);
    Memory baseline;
    WorkBudget original(credits), repairGrant(credits);
    auto staged = create(graph, original, baseline);
    finish(*staged);
    const auto stage = staged->update(next, batch, request(*next), repairGrant);
    require(stage.accepted(), "stage work reference");
    for (std::uint64_t grant = 0; grant < stage.work; ++grant) {
        Memory local;
        WorkBudget initial(credits), cut(grant);
        auto old = create(graph, initial, local);
        finish(*old);
        const auto live = local.live;
        auto refused = old->update(next, batch, request(*next), cut);
        require(!refused.accepted() && refused.problem == SearchStatus::workLimit
                    && old->report().search.status == SearchStatus::found
                    && old->report().graph == graph->version && local.live == live,
                "every preflight work refusal preserves old tables and snapshot");
    }
    for (bool allocationFailure : {false, true}) {
        Memory local;
        WorkBudget initial(credits), fresh(credits);
        auto old = create(graph, initial, local);
        finish(*old);
        const auto live = local.live;
        auto checked = std::make_shared<Graph>(*next);
        checked->onPresence = [allocationFailure](auto& context) {
            if (allocationFailure) {
                std::pmr::vector<int> value(&context.memory);
                value.resize(1);
            } else
                throw std::runtime_error("preflight callback");
        };
        local.refuse = allocationFailure;
        auto refused = old->update(checked, batch, request(*checked), fresh);
        local.refuse = false;
        require(refused.status == IncrementalUpdateStatus::refused
                    && refused.problem
                           == (allocationFailure ? SearchStatus::allocationFailure
                                                 : SearchStatus::callbackFailure)
                    && old->report().graph == graph->version
                    && old->report().search.status == SearchStatus::found && local.live == live,
                "preflight allocation/callback refusal preserves old tables");
        require(old->report().totalWork == old->report().search.statistics.work + refused.work,
                "rejected preflight work remains in session ledger");
        verify(*old, *graph);
    }
    std::printf(
        "incremental probe work=%llu allocations=%zu retained_peak=%zu scratch_peak=%zu control=%zu stage=%llu\n",
        static_cast<unsigned long long>(used),
        allocations,
        retained,
        scratch,
        report.search.statistics.controlBytes,
        static_cast<unsigned long long>(stage.work));
}
void validity() {
    for (int exponent : {-1021, -500, -1, 0, 1, 500, 1000})
        for (unsigned length : {2, 4, 8, 16}) {
            auto graph = informedGraph(exponent, length);
            Memory memory;
            WorkBudget work(credits);
            auto session = create(graph, work, memory);
            const auto report = finish(*session);
            require(report.search.cost == oracle(*graph).first.rounded(),
                    "informed bound uses exact additive metric");
            verify(*session, *graph, 1);
        }
    const std::vector nested{
        std::pair{SearchSourceStatus::missingData, SearchStatus::missingData},
        std::pair{SearchSourceStatus::unsupported, SearchStatus::unsupported},
        std::pair{SearchSourceStatus::workLimit, SearchStatus::workLimit},
        std::pair{SearchSourceStatus::memoryLimit, SearchStatus::memoryLimit},
        std::pair{SearchSourceStatus::stateLimit, SearchStatus::stateLimit},
        std::pair{SearchSourceStatus::stale, SearchStatus::stale},
        std::pair{SearchSourceStatus::allocationFailure, SearchStatus::allocationFailure},
        std::pair{SearchSourceStatus::callbackFailure, SearchStatus::callbackFailure},
        std::pair{SearchSourceStatus::numericRange, SearchStatus::numericRange},
        std::pair{static_cast<SearchSourceStatus>(255), SearchStatus::invalidSource}};
    for (const auto [source, status] : nested)
        for (unsigned boundary = 0; boundary < 3; ++boundary) {
            auto graph = line();
            if (boundary == 0)
                graph->presenceStatus = source;
            else if (boundary == 1)
                graph->arcStatus = source;
            else
                graph->boundStatus = source;
            Memory memory;
            WorkBudget work(credits);
            auto session = create(graph, work, memory);
            require(finish(*session).search.status == status,
                    "nested graph refusal preserved at every callback boundary");
        }
    for (unsigned bad = 0; bad < 8; ++bad) {
        auto graph = line();
        if (bad == 0)
            graph->edges[0].cost = -1;
        if (bad == 1)
            graph->edges[0].cost = std::numeric_limits<double>::infinity();
        if (bad == 2)
            graph->bounds[0] = std::numeric_limits<double>::quiet_NaN();
        if (bad == 3)
            graph->bounds.back() = 1;
        if (bad == 4)
            graph->bounds[1] = 10;
        if (bad == 5)
            graph->wrongDirection = true;
        if (bad == 6)
            graph->duplicates = true;
        if (bad == 7)
            graph->onArcs = [](auto&) { throw std::runtime_error("host graph exception"); };
        graph->ignoreStop = true;
        Memory memory;
        WorkBudget work(credits);
        auto session = create(graph, work, memory);
        require(finish(*session).search.status
                    == (bad == 7 ? SearchStatus::callbackFailure : SearchStatus::invalidSource),
                "invalid graph data cannot become success even when false is ignored");
    }
    {
        auto graph = line();
        Memory memory;
        WorkBudget work(credits);
        auto session = create(graph, work, memory);
        ++graph->version.revision;
        require(finish(*session).search.status == SearchStatus::stale,
                "mutation before first advance");
    }
    {
        auto graph = line();
        Memory memory;
        WorkBudget work(credits);
        auto session = create(graph, work, memory);
        graph->onPresence = [&](auto&) { ++graph->version.revision; };
        require(finish(*session).search.status == SearchStatus::stale, "mutation during callback");
    }
    {
        auto graph = line();
        Memory memory;
        WorkBudget work(credits);
        auto session = create(graph, work, memory);
        graph->onArcs = [&](auto&) { session->advance(1); };
        require(finish(*session).search.status == SearchStatus::invalidSource,
                "ignored reentrant search latched");
    }
    {
        auto graph = line();
        Memory memory;
        WorkBudget work(credits);
        auto session = create(graph, work, memory);
        graph->onArcs = [&](auto&) { session->cancel(); };
        require(finish(*session).search.status == SearchStatus::cancelled,
                "cancel within callback");
    }
    {
        auto graph = line();
        graph->onPresence = [](auto& c) {
            try {
                std::pmr::vector<int> ignored(&c.memory);
                ignored.resize(8192);
            } catch (const std::bad_alloc&) {}
        };
        Memory memory;
        WorkBudget work(credits);
        auto cap = limits;
        cap.maximumScratchBytes = 16;
        auto session = create(graph, work, memory, cap);
        require(finish(*session).search.status == SearchStatus::memoryLimit,
                "source cannot conceal scratch cap refusal");
    }
    {
        auto graph = line();
        graph->edge(0, 1, std::numeric_limits<double>::max());
        graph->edge(1, 2, std::numeric_limits<double>::max());
        Memory memory;
        WorkBudget work(credits);
        auto session = create(graph, work, memory);
        require(finish(*session).search.status == SearchStatus::numericRange,
                "cost addition overflow");
    }
    {
        auto graph = line();
        graph->edge(0, 1, std::numeric_limits<double>::max());
        graph->edge(1, 2, 0);
        Memory memory;
        WorkBudget work(credits);
        auto session = create(graph, work, memory);
        verify(*session, *graph);
    }
    {
        auto graph = std::make_shared<Graph>(4);
        graph->edge(0, 1, .5);
        graph->edge(1, 2, .5);
        graph->edge(0, 2, std::nextafter(1., 2.));
        graph->edge(2, 3, std::ldexp(1., 100));
        Memory memory;
        WorkBudget work(credits);
        auto session = create(graph, work, memory);
        const auto result = finish(*session);
        // The two public totals round to the same value, but their exact costs
        // differ. Minimize exact cost before hops; never treat display as a key.
        const auto expected = oracle(*graph);
        std::vector<SearchPathStep> path(result.search.pathSize);
        require(result.search.status == SearchStatus::found
                    && result.search.cost == expected.first.rounded() && expected.second == 3
                    && result.search.pathSize == 4
                    && session->copyPath(path) == SearchCopyStatus::copied && path[2].cost == 1,
                "rounded display collision preserves exact lower-cost path");
    }
    {
        auto graph = line();
        Memory memory;
        WorkBudget work(credits), repairWork(credits);
        auto session = create(graph, work, memory);
        verify(*session, *graph);
        auto next = std::make_shared<Graph>(*graph);
        ++next->version.revision;
        next->onPresence = [&](auto&) { session->cancel(); };
        auto batch = changes(*graph, *next, next->ids);
        const auto result = session->update(next, batch, request(*next), repairWork);
        require(result.status == IncrementalUpdateStatus::terminal
                    && result.problem == SearchStatus::cancelled
                    && session->report().graph == graph->version,
                "cancellation during preflight is terminal without rebinding snapshot");
    }
    {
        auto graph = line();
        Memory memory;
        WorkBudget work(credits), repairWork(credits);
        auto session = create(graph, work, memory);
        verify(*session, *graph);
        auto next = std::make_shared<Graph>(*graph);
        ++next->version.revision;
        auto batch = changes(*graph, *next, next->ids);
        graph->onDestroy = [raw = session.get()] { raw->cancel(); };
        graph.reset();
        const auto result = session->update(next, batch, request(*next), repairWork);
        require(
            result.status == IncrementalUpdateStatus::terminal
                && result.problem == SearchStatus::cancelled
                && session->report().search.status == SearchStatus::cancelled
                && session->report().graph == next->version,
            "last snapshot release cannot erase a reentrant cancellation or roll back accepted metadata");
    }
    {
        auto graph = line();
        Memory memory;
        WorkBudget work(credits), repairWork(credits);
        auto session = create(graph, work, memory);
        verify(*session, *graph);
        auto next = std::make_shared<Graph>(*graph);
        ++next->version.revision;
        next->bounds[1] = .5;
        auto batch = changes(*graph, *next, next->ids);
        const auto result = session->update(next, batch, request(*next), repairWork);
        require(
            result.status == IncrementalUpdateStatus::refused
                && result.problem == SearchStatus::invalidSource
                && session->report().search.status == SearchStatus::found,
            "changed bound semantics refuse without resetting the cache or using zero fallback");
    }
    {
        auto graph = line();
        graph->complete = SearchSourceStatus::missingData;
        Memory memory;
        WorkBudget work(credits);
        auto session = create(graph, work, memory);
        verify(*session, *graph);
        auto incomplete = std::make_shared<Graph>(3);
        incomplete->complete = SearchSourceStatus::missingData;
        WorkBudget absent(credits);
        auto stopped = create(incomplete, absent, memory);
        require(finish(*stopped).search.status == SearchStatus::missingData,
                "exhaustion of partial graph is not noPath");
    }
}
void composition() {
    {
        auto informed = informedGraph(), zero = std::make_shared<Graph>(*informed);
        zero->version.identity++;
        zero->requestDomain++;
        std::fill(zero->bounds.begin(), zero->bounds.end(), 0);
        Memory memory;
        WorkBudget informedWork(credits), zeroWork(credits);
        auto first = create(informed, informedWork, memory),
             second = create(zero, zeroWork, memory);
        while (first->report().search.status == SearchStatus::inProgress
               || second->report().search.status == SearchStatus::inProgress) {
            first->advance(1);
            second->advance(1);
        }
        verify(*first, *informed, 1);
        verify(*second, *zero, 1);
        require(first->report().search.cost == oracle(*informed).first.rounded()
                    && second->report().search.cost == first->report().search.cost,
                "informed and zero-bound sessions share the exact objective independently");
    }
    auto graph = line();
    Memory memory;
    WorkBudget firstWork(credits), secondWork(credits);
    auto first = create(graph, firstWork, memory), second = create(graph, secondWork, memory);
    while (first->report().search.status == SearchStatus::inProgress
           || second->report().search.status == SearchStatus::inProgress) {
        first->advance(1);
        second->advance(1);
    }
    require(first->report().search.cost == 2 && second->report().search.cost == 2,
            "interleaved sessions share graph without sharing workspace");
    first->cancel();
    require(second->report().search.status == SearchStatus::found
                && second->report().search.pathSize == 3,
            "one cancelled session cannot cancel another");
    std::weak_ptr<const RevisableSearchGraph> weak = graph;
    graph.reset();
    require(!weak.expired(), "sessions retain graph owner");
    first.reset();
    second.reset();
    require(weak.expired() && memory.live == 0, "all graph/workspace owners retired");
    graph = line();
    IncrementalSearchRegistry registry;
    WorkBudget work(credits);
    require(registry.create("missing", graph, request(*graph), limits, work, memory).status
                == IncrementalCreationStatus::unknownStrategy,
            "no unknown strategy fallback");
    require(
        registry.create(searchAlgorithms::lpaStar, {}, request(*graph), limits, work, memory).status
            == IncrementalCreationStatus::invalidInput,
        "missing graph input");
    require(!registry.add("", {}) && !registry.add("invalid", {}), "invalid factory");
    require(registry.add("host.null",
                         [](auto, auto, auto, auto&, auto&) {
                             return std::unique_ptr<IncrementalSearchSession>{};
                         }),
            "extension registration");
    require(registry.create("host.null", graph, request(*graph), limits, work, memory).status
                == IncrementalCreationStatus::invalidFactory,
            "empty factory result");
    require(registry.add(
                "host.throw",
                [](auto, auto, auto, auto&, auto&) -> std::unique_ptr<IncrementalSearchSession> {
                    throw std::runtime_error("factory");
                }),
            "throwing factory registration");
    require(registry.create("host.throw", graph, request(*graph), limits, work, memory).status
                == IncrementalCreationStatus::callbackFailure,
            "factory exception retained");
    auto ready = create(graph, work, memory);
    const auto calls = graph->calls, allocations = memory.allocations;
    ready->advance(0);
    require(graph->calls == calls && memory.allocations == allocations && work.used() == 0,
            "zero slice has no callback/allocation/credit reset");
    verify(*ready, *graph);
    auto profile = std::make_shared<Graph>(*graph);
    profile->version.identity++;
    profile->requestDomain = 902;
    profile->edge(0, 1, 0);
    WorkBudget profileWork(credits);
    auto separate = create(profile, profileWork, memory);
    verify(*separate, *profile);
    require(ready->report().search.cost == 2 && separate->report().search.cost == 1,
            "different profile graph cannot contaminate another session");
}
}
namespace {
void destinationRoutes() {
    Graph graph(6);
    const auto goal = graph.ids[5];
    const auto start = graph.ids[0];
    // The two totals round to 2^53. Only the route via state 2 is cheaper.
    const double wide = 0x1p53;
    graph.edge(0, 1, wide);
    graph.edge(1, 5, 1);
    graph.edge(0, 2, wide);
    graph.edge(2, 5, .25);
    graph.edge(2, 3, 0);
    graph.edge(3, 2, 0);
    graph.edge(5, 4, 0); // Reachable FROM the root, with no route TO it.
    Memory memory;
    WorkBudget buildWork(credits);
    auto built = buildDestinationField(graph, goal, {16, 32, 32768}, buildWork, memory);
    require(built.field && built.field->size() == 5
                && built.statistics.residentBytes < built.statistics.peakBytes,
            "one compact directed table remains after reverse traversal");
    WorkBudget first(32), second(32);
    const auto shared = *built.field;
    const auto calls = graph.calls;
    const auto allocations = memory.allocations;
    const auto chosen = shared.lookup(start, graph.version, first);
    require(chosen.step && chosen.step->target == graph.ids[2]
                && chosen.step->action == graph.edges[2].action,
            "retain the original action selected by exact cost");
    const auto cycle = shared.lookup(graph.ids[3], graph.version, second);
    const auto afterCycle = shared.lookup(graph.ids[2], graph.version, second);
    require(cycle.step && cycle.step->target == graph.ids[2] && afterCycle.step
                && afterCycle.step->target == goal
                && shared.lookup(goal, graph.version, second).status == SearchStatus::found
                && !shared.lookup(goal, graph.version, second).step
                && shared.lookup(graph.ids[4], graph.version, second).status == SearchStatus::noPath
                && graph.calls == calls && memory.allocations == allocations,
            "zero-cost cycles terminate, distinct grants only read the shared table");
}
void destinationResources() {
    Graph graph(3);
    graph.edge(0, 1, 1);
    graph.edge(1, 2, 1);
    Memory memory;
    const auto root = graph.ids.back();
    const auto attempt = [&](SearchLimits bounds, std::uint64_t credits) {
        WorkBudget work(credits);
        return buildDestinationField(graph, root, bounds, work, memory);
    };
    const SearchLimits allowed{8, 8, 32768};
    const auto limited = attempt({8, 8, 1}, credits);
    const auto state = attempt({1, 8, 32768}, credits);
    const auto budget = attempt(allowed, 2);
    require(limited.status == SearchStatus::memoryLimit && !limited.field
                && state.status == SearchStatus::stateLimit && !state.field
                && budget.status == SearchStatus::workLimit && !budget.field && memory.live == 0,
            "a quota failure leaves no table or scratch alive");
    graph.complete = SearchSourceStatus::missingData;
    const auto partial = attempt(allowed, credits);
    graph.complete = SearchSourceStatus::ready;
    graph.onArcs = [&](WorkContext&) { ++graph.version.revision; };
    const auto changed = attempt(allowed, credits);
    graph.onArcs = {};
    graph.wrongDirection = true;
    const auto reversed = attempt(allowed, credits);
    graph.wrongDirection = false;
    require(partial.status == SearchStatus::missingData && !partial.field
                && changed.status == SearchStatus::stale && !changed.field
                && reversed.status == SearchStatus::invalidSource && !reversed.field
                && memory.live == 0,
            "incomplete, stale and malformed graphs cannot publish");
    auto built = attempt(allowed, credits);
    WorkBudget expired(1), work(8);
    require(built.field
                && built.field->lookup(graph.ids[0], graph.version, expired).status
                       == SearchStatus::workLimit,
            "lookup uses its reader's budget");
    ++graph.version.revision;
    require(built.field->lookup(root, graph.version, work).status == SearchStatus::stale,
            "a new revision rejects even the zero preference");
    built.field.reset();
    require(memory.live == 0, "last reader releases table and quota owner");
}

void destinationRanking() {
    Graph graph(6);
    const auto [start, expensive, shortCut, far, disconnected, absent] = std::array{
        graph.ids[0], graph.ids[1], graph.ids[2], graph.ids[3], graph.ids[4], graph.ids[5]};
    graph.edge(0, 1, 3);
    graph.edge(0, 2, 1);
    graph.edge(2, 1, 0);
    graph.edge(1, 2, 0);
    graph.edge(1, 3, 1);
    graph.edge(4, 0, 0);
    graph.live[5] = false;
    const std::array candidates{DestinationCandidate{1, absent, true, 0},
                                DestinationCandidate{2, disconnected, true, 0},
                                DestinationCandidate{11, expensive, true, 1},
                                DestinationCandidate{12, expensive, true, 0},
                                DestinationCandidate{3, far, false, 0},
                                DestinationCandidate{9, far, true, 0},
                                DestinationCandidate{20, start, true, 0},
                                DestinationCandidate{21, shortCut, false, 0}};
    Memory memory;
    WorkBudget work(credits);
    std::array<DestinationRank, candidates.size()> output{};
    const auto report = rankDestinations(
        graph, graph.version, start, candidates, output, {32, 32, 32768}, work, memory);
    require(report.status == SearchStatus::found && report.revision == graph.version
                && report.traversal.expansions == 4 && report.traversal.staleEntries == 1
                && report.work == work.used() && report.peakBytes == memory.peak
                && memory.live == 0,
            "one exact forward traversal with charged scratch");
    const std::array<std::uint64_t, 8> ordered{20, 12, 9, 11, 1, 2, 3, 21};
    for (std::size_t index = 0; index < ordered.size(); ++index)
        require(output[index].candidate.id == ordered[index], "ranked reachable costs then IDs");
    require(output[1].costs && output[1].costs->route == 1 && output[1].costs->total == 1
                && output[3].costs && output[3].costs->route == 1 && output[3].costs->total == 2
                && output[4].eligibility == DestinationEligibility::absent
                && output[5].eligibility == DestinationEligibility::unreachable
                && output[6].eligibility == DestinationEligibility::excluded && !output[4].costs
                && !output[5].costs && !output[6].costs,
            "observations change the ranking while preserving the route cost and eligibility");
}

void destinationExactRanking() {
    Graph graph(5);
    graph.edge(0, 1, 1);
    graph.edge(1, 2, 0x1p-80);
    graph.edge(1, 3, 0);
    graph.edge(3, 4, 1);
    std::array candidates{DestinationCandidate{1, graph.ids[2], true, 0},
                          DestinationCandidate{9, graph.ids[3], true, 0},
                          DestinationCandidate{4, graph.ids[3], true, 0x1p-80}};
    // Both displayed scores round to 1. A widened score from the search
    // survives queue destruction through publication under the shared quota.
    graph.complete = SearchSourceStatus::missingData;
    bool exhausted{};
    graph.onExhaustion = [&] { exhausted = true; };
    Memory memory;
    WorkBudget work(credits);
    std::array<DestinationRank, candidates.size()> output{};
    const auto report = rankDestinations(
        graph, graph.version, graph.ids[0], candidates, output, {32, 32, 32768}, work, memory);
    require(report.status == SearchStatus::found && report.traversal.expansions == 3
                && report.traversal.states == 5 && !exhausted && memory.live == 0,
            "stop before expanding the last target, with no exhaustive coverage query");
    require(output[0].candidate.id == 9 && output[1].candidate.id == 1
                && output[2].candidate.id == 4,
            "exact mathematical order precedes ID ties even when rounded totals are equal");
    for (const auto& item : output)
        require(item.costs && item.costs->route == 1 && item.costs->total == 1,
                "display rounding never determines the sort order");
}

void destinationRankingRefusals() {
    Graph graph(4);
    graph.edge(0, 1, 1);
    graph.edge(1, 2, 1);
    Memory memory;
    const auto originalVersion = graph.version;
    const SearchLimits limits{16, 16, 32768};
    std::array candidates{DestinationCandidate{1, graph.ids[1], true, 0},
                          DestinationCandidate{2, graph.ids[2], true, 0}};
    constexpr auto sentinel = std::numeric_limits<std::uint64_t>::max();
    std::array<DestinationRank, candidates.size()> output{};
    const auto attempt =
        [&](SearchStatus expected, SearchLimits cap, std::uint64_t grant, std::size_t capacity) {
            WorkBudget work(grant);
            for (auto& item : output)
                item.candidate.id = sentinel;
            const auto report = rankDestinations(graph,
                                                 originalVersion,
                                                 graph.ids.front(),
                                                 candidates,
                                                 std::span(output).first(capacity),
                                                 cap,
                                                 work,
                                                 memory);
            require(report.status == expected && report.work == work.used() && memory.live == 0,
                    "refusal propagates without retained allocations");
            if (expected != SearchStatus::found)
                for (const auto& item : output)
                    require(item.candidate.id == sentinel, "refusal never publishes a prefix");
            return report.work;
        };
    const auto used = attempt(SearchStatus::found, limits, credits, output.size());
    attempt(SearchStatus::workLimit, limits, used - 1, output.size());
    attempt(SearchStatus::memoryLimit, {16, 16, 1}, credits, output.size());
    attempt(SearchStatus::stateLimit, {2, 16, 32768}, credits, output.size());
    attempt(SearchStatus::frontierLimit, {16, 0, 32768}, credits, output.size());
    attempt(SearchStatus::invalidSource, limits, credits, 1);
    memory.refuse = true;
    attempt(SearchStatus::allocationFailure, limits, credits, output.size());
    memory.refuse = false;
    graph.wrongDirection = true;
    attempt(SearchStatus::invalidSource, limits, credits, output.size());
    graph.wrongDirection = false;
    candidates[1].terminalCost = -1;
    attempt(SearchStatus::invalidSource, limits, credits, output.size());
    candidates[1].terminalCost = std::numeric_limits<double>::max();
    attempt(SearchStatus::numericRange, limits, credits, output.size());
    candidates[1].terminalCost = 0;
    candidates[1].id = candidates[0].id;
    attempt(SearchStatus::invalidSource, limits, credits, output.size());
    candidates[1].id = 2;
    candidates[1].state = graph.ids.back();
    graph.complete = SearchSourceStatus::missingData;
    attempt(SearchStatus::missingData, limits, credits, output.size());
    graph.complete = SearchSourceStatus::ready;
    graph.onArcs = [&](WorkContext&) { ++graph.version.revision; };
    attempt(SearchStatus::stale, limits, credits, output.size());
    graph.onArcs = {};
    attempt(SearchStatus::stale, limits, credits, output.size());
}
}
int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view name = argv[1];
        if (name == "repair")
            repair();
        else if (name == "updates")
            updates();
        else if (name == "resources")
            resources();
        else if (name == "validity")
            validity();
        else if (name == "composition")
            composition();
        else if (name == "destination-routes")
            destinationRoutes();
        else if (name == "destination-resources")
            destinationResources();
        else if (name == "ranking-routes")
            destinationRanking();
        else if (name == "ranking-exact")
            destinationExactRanking();
        else if (name == "ranking-refusals")
            destinationRankingRefusals();
        else
            return 2;
        std::printf("PASS incremental %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "incremental: %s\n", error.what());
        return 1;
    }
}
