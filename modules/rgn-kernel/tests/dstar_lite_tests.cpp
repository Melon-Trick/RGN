// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/incremental_search.h>
#include "support/cost_oracle.h"
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
using Memory = rgn_tests::TrackingResource;
using Cost = rgn_tests::CostOracle;
constexpr std::uint64_t credits = 10000000;
constexpr IncrementalSearchLimits caps{512, 512, 1 << 20, 1 << 20, 512};
std::string_view algorithm = searchAlgorithms::dStarLite;
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
struct Graph final : RevisableSearchGraph {
    SourceRevision version{810, 1};
    std::size_t count;
    std::vector<SearchArc> edges;
    std::vector<bool> live;
    double unit{};
    bool duplicate{}, wrong{};
    SearchSourceStatus status{SearchSourceStatus::ready};
    mutable bool inside{};
    std::function<void()> callback, destroy;
    explicit Graph(std::size_t n) : count(n), live(n, true) {}
    ~Graph() override {
        if (destroy)
            destroy();
    }
    struct Leave {
        bool& value;
        ~Leave() {
            value = false;
        }
    };
    void enter() const {
        require(!inside, "callbacks never nest");
        inside = true;
    }
    SourceRevision revision() const noexcept override {
        return version;
    }
    SearchPresence presence(SearchState state, WorkContext&) const override {
        enter();
        Leave leave{inside};
        if (callback)
            callback();
        return {status, state.value < count && live[state.value]};
    }
    SearchBound estimate(SearchState from, SearchState to, WorkContext&) const override {
        enter();
        Leave leave{inside};
        if (callback)
            callback();
        return {status, std::abs(double(from.value) - double(to.value)) * unit};
    }
    SearchSourceStatus arcs(SearchState state,
                            SearchAdjacency direction,
                            SearchArcSink& sink,
                            WorkContext& context) const override {
        enter();
        Leave leave{inside};
        if (callback)
            callback();
        for (auto edge : edges) {
            if (!context.work.consume(1))
                return SearchSourceStatus::workLimit;
            if (!live[edge.from.value] || !live[edge.target.value]
                || (direction == SearchAdjacency::incoming ? edge.target : edge.from) != state)
                continue;
            if (wrong)
                std::swap(edge.from, edge.target);
            if (!sink.offer(edge))
                break;
            if (duplicate && !sink.offer(edge))
                break;
        }
        return status;
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        return status;
    }
    void edge(std::size_t a, std::size_t b, std::optional<double> cost) {
        auto i = std::find_if(edges.begin(), edges.end(), [&](const auto& e) {
            return e.from.value == a && e.target.value == b;
        });
        if (i != edges.end()) {
            if (cost)
                i->cost = *cost;
            else
                edges.erase(i);
        } else if (cost)
            edges.push_back({{a}, {b}, {a * count + b}, *cost, 0});
    }
};
IncrementalSearchRequest request(const Graph& g, std::size_t start = 0, std::uint64_t epoch = 1) {
    return {{start}, {g.count - 1}, {811, epoch}};
}
auto create(std::shared_ptr<Graph> g,
            WorkBudget& work,
            Memory& memory,
            IncrementalSearchLimits limits = caps) {
    auto made = IncrementalSearchRegistry().create(algorithm, g, request(*g), limits, work, memory);
    require(made.status == IncrementalCreationStatus::ready && bool(made.session),
            "actual D* Lite factory");
    return std::move(made.session);
}
IncrementalSearchReport finish(IncrementalSearchSession& session) {
    for (unsigned n = 0; n < 10000; ++n) {
        auto r = session.advance(1);
        if (r.search.status != SearchStatus::inProgress)
            return r;
    }
    throw std::runtime_error("finite D* Lite must terminate");
}
SearchChangeSet batch(const Graph& from, const Graph& to, std::span<const SearchState> local = {}) {
    std::vector<SearchState> ids;
    for (std::size_t i = 0; i < to.count; ++i)
        ids.push_back({i});
    WorkBudget work(credits);
    auto made =
        SearchChangeSetBuilder()
            .states(local.empty() ? std::span<const SearchState>(ids) : local)
            .build(
                from.version, to.version, {512, 1 << 20}, work, *std::pmr::new_delete_resource());
    require(bool(made.changes), "complete batch owned");
    return *made.changes;
}
void verify(IncrementalSearchSession& session, const Graph& g, std::size_t start) {
    using Label = std::pair<Cost, std::uint64_t>;
    std::vector<Label> oracle(g.count);
    oracle[start] = {0, 0};
    for (std::size_t pass = 1; pass < g.count; ++pass) {
        auto old = oracle;
        for (const auto& edge : g.edges)
            if (g.live[edge.from.value] && g.live[edge.target.value]
                && old[edge.from.value].first.finite())
                oracle[edge.target.value] = std::min(
                    oracle[edge.target.value],
                    Label{old[edge.from.value].first + edge.cost, old[edge.from.value].second + 1});
    }
    const auto wanted = oracle.back();
    const auto result = finish(session);
    if (wanted.first.finite()) {
        if (result.search.status != SearchStatus::found)
            std::fprintf(stderr,
                         "status=%d start=%zu epoch=%llu\n",
                         int(result.search.status),
                         start,
                         (unsigned long long)result.episode);
        require(result.search.status == SearchStatus::found
                    && result.search.cost == wanted.first.rounded(),
                "backward repair equals independent forward exact Bellman-Ford");
        std::vector<SearchPathStep> output(result.search.pathSize);
        require(session.copyPath(output) == SearchCopyStatus::copied, "atomic forward path copy");
        require(output.front().state.value == start && !output.front().action
                    && output.front().cost == 0 && output.back().state.value == g.count - 1,
                "canonical forward anchors");
        Cost total(0);
        for (std::size_t i = 1; i < output.size(); ++i) {
            auto edge = std::find_if(g.edges.begin(), g.edges.end(), [&](const auto& e) {
                return e.from == output[i - 1].state && e.target == output[i].state
                       && output[i].action == e.action;
            });
            require(edge != g.edges.end(), "original directed action, never an inverted movement");
            total = total + edge->cost;
            require(total.rounded() == output[i].cost, "exact forward prefix rounding");
        }
        require(total == wanted.first && output.size() - 1 == wanted.second,
                "exact selected cost AND minimal hops");
    } else
        require(result.search.status == SearchStatus::noPath, "explicit noPath matches oracle");
}
std::shared_ptr<Graph> line(std::size_t n = 5) {
    auto g = std::make_shared<Graph>(n);
    for (std::size_t i = 1; i < n; ++i)
        g->edge(i - 1, i, 1);
    return g;
}
void repair() {
    std::mt19937 random(20261105);
    std::size_t episodes{};
    for (unsigned trial = 0; trial < 64; ++trial) {
        Memory memory;
        auto g = std::make_shared<Graph>(3 + random() % 6);
        auto work = std::make_unique<WorkBudget>(credits);
        auto session = create(g, *work, memory);
        verify(*session, *g, 0);
        ++episodes;
        for (unsigned edit = 0; edit < 32; ++edit) {
            auto next = std::make_shared<Graph>(*g);
            ++next->version.revision;
            const auto a = random() % g->count, b = random() % g->count;
            next->edge(a, b, random() % 4 ? std::optional(double(random() % 4)) : std::nullopt);
            const auto start = random() % g->count;
            auto grant = std::make_unique<WorkBudget>(credits);
            const std::array<SearchState, 2> dirty{{{a}, {b}}};
            require(
                session
                    ->update(next, batch(*g, *next, dirty), request(*next, start, edit + 2), *grant)
                    .accepted(),
                "local complete graph change and canonical start move accepted together");
            work = std::move(grant);
            g = std::move(next);
            verify(*session, *g, start);
            ++episodes;
        }
    }
    for (double scale : {std::ldexp(1., -1000), 1., std::ldexp(1., 900)}) {
        Memory memory;
        auto g = line();
        g->unit = scale;
        for (auto& e : g->edges)
            e.cost = scale;
        g->edge(0, 4, scale * 8);
        WorkBudget work(credits);
        auto session = create(g, work, memory);
        verify(*session, *g, 0);
        auto next = std::make_shared<Graph>(*g);
        ++next->version.revision;
        next->edge(2, 3, std::nullopt);
        WorkBudget repair(credits);
        require(session->update(next, batch(*g, *next), request(*next, 1, 2), repair).accepted(),
                "informed directed detour repair");
        verify(*session, *next, 1);
    }
    {
        Memory memory;
        auto g = line(4);
        g->edges[0].cost = 1;
        g->edges[1].cost = std::ldexp(1., -53);
        g->edges[2].cost = std::ldexp(1., -53);
        WorkBudget work(credits);
        auto session = create(g, work, memory);
        verify(*session, *g, 0);
    }
    {
        Memory memory;
        auto g = line(4);
        g->edges[0].cost = 1;
        g->edges[1].cost = std::numeric_limits<double>::denorm_min();
        g->edges[2].cost = g->edges[1].cost;
        WorkBudget work(credits), moved(credits);
        auto session = create(g, work, memory);
        verify(*session, *g, 0);
        require(session->reanchor(request(*g, 1, 2), moved).accepted(),
                "wide suffix retained after canonical start move");
        verify(*session, *g, 1);
    }
    {
        Memory memory;
        auto g = std::make_shared<Graph>(4);
        g->edge(0, 1, 0);
        g->edge(1, 2, 0);
        g->edge(2, 1, 0);
        g->edge(2, 3, 1);
        WorkBudget work(credits);
        auto s = create(g, work, memory);
        verify(*s, *g, 0);
        auto owner = std::make_unique<WorkBudget>(credits);
        for (unsigned edit = 0; edit < 4; ++edit) {
            auto next = std::make_shared<Graph>(*g);
            ++next->version.revision;
            if (edit < 2)
                next->edge(2, 3, edit == 0 ? std::nullopt : std::optional(1.));
            else
                next->live[1] = edit == 3;
            auto grant = std::make_unique<WorkBudget>(credits);
            require(
                s->update(next, batch(*g, *next), request(*next, 0, edit + 2), *grant).accepted(),
                "zero cycle disconnection/return and state presence change");
            owner = std::move(grant);
            g = next;
            verify(*s, *g, 0);
        }
    }
    {
        Memory memory;
        auto g = line(3);
        auto alternative = g->edges.front();
        alternative.action = {999};
        alternative.cost = 7;
        g->edges.push_back(alternative);
        WorkBudget initial(credits), raised(credits), replaced(credits);
        auto s = create(g, initial, memory);
        verify(*s, *g, 0);
        auto next = std::make_shared<Graph>(*g);
        ++next->version.revision;
        next->edge(0, 1, 10);
        require(s->update(next, batch(*g, *next), request(*next, 0, 2), raised).accepted(),
                "parallel alternative becomes cheapest after selected action raises");
        verify(*s, *next, 0);
        auto final = std::make_shared<Graph>(*next);
        ++final->version.revision;
        final->edge(0, 1, 7);
        std::erase_if(final->edges, [](const SearchArc& edge) { return edge.action.value == 999; });
        require(s->update(final, batch(*next, *final), request(*final, 0, 3), replaced).accepted(),
                "selected action removed but exact total unchanged");
        verify(*s, *final, 0);
    }
    std::printf(
        "%.*s exact oracle episodes=%zu, plus informed/fractional/presence/parallel cases\n",
        int(algorithm.size()),
        algorithm.data(),
        episodes);
}
void moving() {
    Memory memory;
    auto g = std::make_shared<Graph>(5);
    g->unit = 1;
    g->edge(0, 4, 4);
    g->edge(1, 4, 10);
    g->edge(2, 4, 100);
    g->edge(3, 4, 100);
    WorkBudget initial(credits), moved(credits), back(credits), goal(credits);
    auto session = create(g, initial, memory);
    verify(*session, *g, 0);
    const auto states = session->report().search.statistics.states;
    std::weak_ptr<Graph> owner = g;
    require(session->reanchor(request(*g, 3, 2), moved).accepted(),
            "new start on SAME snapshot needs no fake graph revision");
    verify(*session, *g, 3);
    require((algorithm == searchAlgorithms::dStar
             || session->report().search.statistics.staleEntries > 0)
                && session->report().search.statistics.states == states,
            "algorithm preserves workspace; D* Lite exercises lazy km rekeys");
    require(session->reanchor(request(*g, 0, 3), back).accepted(),
            "canonical departure can move back without remapping IDs");
    verify(*session, *g, 0);
    require(session->reanchor(request(*g, 4, 4), goal).accepted(), "start reaches terminal");
    verify(*session, *g, 4);
    require(session->report().search.pathSize == 1, "zero-transition arrival");
    auto unavailable = std::make_shared<Graph>(*g);
    unavailable->live[2] = false;
    ++unavailable->version.revision;
    WorkBudget edit(credits), reject(credits);
    require(session->update(unavailable, batch(*g, *unavailable), request(*unavailable, 4, 5), edit)
                .accepted(),
            "unrelated state removed");
    verify(*session, *unavailable, 4);
    require(session->reanchor(request(*unavailable, 2, 6), reject).status
                == IncrementalUpdateStatus::refused,
            "absent start refused before commit");
    g.reset();
    require(owner.expired(), "old view retired rather than chained");
    {
        auto sparse = std::make_shared<Graph>(6);
        sparse->edge(0, 5, 1);
        WorkBudget first(credits), move(credits);
        auto query = create(sparse, first, memory);
        verify(*query, *sparse, 0);
        require(query->reanchor(request(*sparse, 4, 2), move).accepted(),
                "present canonical start not previously retained");
        verify(*query, *sparse, 4);
    }
}
void updates() {
    Memory memory;
    auto g = line();
    WorkBudget work(credits), other(credits);
    auto session = create(g, work, memory);
    require(session->reanchor(request(*g, 1, 2), other).status == IncrementalUpdateStatus::busy,
            "no hidden move queue while computing");
    verify(*session, *g, 0);
    const auto old = session->report();
    auto changed = request(*g, 1, 2);
    changed.terminal = {3};
    require(session->reanchor(changed, other).status == IncrementalUpdateStatus::requiresRestart,
            "moving terminal requires restart");
    require(session->reanchor(request(*g, 0, 2), other).status
                    == IncrementalUpdateStatus::invalidUpdate
                && other.used() == 0,
            "no-op does not buy a new grant");
    require(session->reanchor(request(*g, 1, 1), other).status
                == IncrementalUpdateStatus::invalidUpdate,
            "request revision must advance");
    require(session->report().episode == old.episode,
            "preflight rejection preserves episode/workspace");
    auto lpa = IncrementalSearchRegistry().create(
        searchAlgorithms::lpaStar, g, request(*g), caps, other, memory);
    require(lpa.session->reanchor(request(*g, 1, 2), work).status
                == IncrementalUpdateStatus::requiresRestart,
            "LPA* remains fixed-start, no alias");
    for (unsigned fault = 0; fault < 5; ++fault) {
        auto bad = line();
        WorkBudget grant(credits);
        auto query = create(bad, grant, memory);
        if (fault == 0)
            bad->duplicate = true;
        if (fault == 1)
            bad->wrong = true;
        if (fault == 2)
            bad->edges[0].cost = -1;
        if (fault == 3)
            bad->status = SearchSourceStatus::missingData;
        if (fault == 4)
            bad->callback = [&] { query->cancel(); };
        const auto result = finish(*query).search.status;
        require(result
                    == (fault == 3   ? SearchStatus::missingData
                        : fault == 4 ? SearchStatus::cancelled
                                     : SearchStatus::invalidSource),
                "callback/source faults remain explicit");
    }
    {
        auto oldGraph = line();
        auto next = std::make_shared<Graph>(*oldGraph);
        ++next->version.revision;
        auto changes = batch(*oldGraph, *next);
        WorkBudget first(credits), repair(credits);
        auto query = create(oldGraph, first, memory);
        verify(*query, *oldGraph, 0);
        oldGraph->destroy = [&] { query->cancel(); };
        oldGraph.reset();
        const auto result = query->update(next, changes, request(*next, 1, 2), repair);
        require(result.status == IncrementalUpdateStatus::terminal
                    && result.problem == SearchStatus::cancelled && query->report().episode == 2
                    && query->report().graph == next->version,
                "retirement callback cannot fake rollback after D* Lite adoption");
    }
}
void resources() {
    std::size_t count{};
    {
        Memory memory;
        auto g = line();
        WorkBudget work(credits);
        auto session = create(g, work, memory);
        verify(*session, *g, 0);
        count = memory.allocations;
        auto r = session->report();
        std::printf("%.*s control=%zu peak=%zu scratch=%zu allocations=%zu work=%llu\n",
                    int(algorithm.size()),
                    algorithm.data(),
                    r.search.statistics.controlBytes,
                    r.search.statistics.peakBytes,
                    r.peakScratchBytes,
                    count,
                    (unsigned long long)r.search.statistics.work);
    }
    for (std::size_t i = 0; i < count; ++i) {
        Memory memory;
        memory.successfulLimit = i;
        auto g = line();
        WorkBudget work(credits);
        auto session = create(g, work, memory);
        const auto r = finish(*session);
        if (r.search.status == SearchStatus::found) {
            std::vector<SearchPathStep> output(r.search.pathSize, {{999}, std::nullopt, -1});
            require(session->copyPath(output) != SearchCopyStatus::copied,
                    "injected copy allocation refusal");
            require(std::all_of(output.begin(),
                                output.end(),
                                [](const auto& e) { return e.state.value == 999 && e.cost == -1; }),
                    "copy refuses without caller writes");
        } else
            require(r.search.status == SearchStatus::allocationFailure,
                    "each workspace allocation failure surfaces");
        session.reset();
        require(memory.live == 0, "every failed allocation path releases workspace");
    }
    for (unsigned cap = 0; cap < 4; ++cap) {
        Memory memory;
        auto g = line();
        WorkBudget work(credits);
        auto limits = caps;
        if (cap == 0)
            limits.maximumStates = 0;
        if (cap == 1)
            limits.maximumQueuedEntries = 0;
        if (cap == 2)
            limits.maximumRetainedBytes = 0;
        if (cap == 3)
            limits.maximumScratchBytes = 0;
        auto s = create(g, work, memory, limits);
        const auto status = finish(*s).search.status;
        require(status
                    == (cap == 0   ? SearchStatus::stateLimit
                        : cap == 1 ? SearchStatus::frontierLimit
                                   : SearchStatus::memoryLimit),
                "public capacities enforced without growth");
    }
    {
        Memory memory;
        auto g = line();
        WorkBudget work(credits), denied(0);
        auto s = create(g, work, memory);
        verify(*s, *g, 0);
        require(s->reanchor(request(*g, 1, 2), denied).problem == SearchStatus::workLimit
                    && s->report().episode == 1,
                "zero grant preflight does not commit");
    }
    if (algorithm == searchAlgorithms::dStarLite) {
        Memory memory;
        auto g = line(2);
        g->unit = std::numeric_limits<double>::max();
        g->edges[0].cost = g->unit;
        WorkBudget work(credits), arrival(credits), overflow(credits);
        auto s = create(g, work, memory);
        verify(*s, *g, 0);
        require(s->reanchor(request(*g, 1, 2), arrival).accepted(),
                "maximum finite km remains finite");
        verify(*s, *g, 1);
        const auto refused = s->reanchor(request(*g, 0, 3), overflow);
        require(refused.status == IncrementalUpdateStatus::refused
                    && refused.problem == SearchStatus::numericRange && s->report().episode == 2,
                "km overflow refuses before commit, never resets history");
    } else {
        Memory memory;
        auto g = line(3);
        g->edges[0].cost = std::numeric_limits<double>::max();
        g->edges[1].cost = std::numeric_limits<double>::denorm_min();
        WorkBudget grant(credits);
        auto s = create(g, grant, memory);
        require(finish(*s).search.status == SearchStatus::numericRange,
                "original D* refuses an exact cost beyond max instead of saturating");
    }
}
void composition() {
    Memory memory;
    auto g = line();
    WorkBudget a(credits), b(credits), c(credits);
    auto first = create(g, a, memory), second = create(g, b, memory);
    first->advance(1);
    second->advance(1);
    verify(*first, *g, 0);
    verify(*second, *g, 0);
    require(first->reanchor(request(*g, 2, 2), c).accepted(), "isolated canonical departure");
    verify(*first, *g, 2);
    require(second->report().episode == 1 && second->report().search.cost == 4,
            "second session on same immutable graph unchanged");
    auto next = std::make_shared<Graph>(*g);
    ++next->version.revision;
    next->edge(2, 3, std::nullopt);
    auto changes = batch(*g, *next);
    WorkBudget d(credits), e(credits);
    require(first->update(next, changes, request(*next, 2, 3), d).accepted()
                && second->update(next, changes, request(*next, 0, 2), e).accepted(),
            "same complete change owner shared by isolated sessions");
    verify(*first, *next, 2);
    verify(*second, *next, 0);
    first->cancel();
    require(second->report().search.status == SearchStatus::noPath,
            "cancel cannot contaminate other owner");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2 || argc == 3, "one incremental category and optional original strategy");
        if (argc == 3) {
            require(std::string_view(argv[2]) == "dstar", "known strategy selector");
            algorithm = searchAlgorithms::dStar;
        }
        std::string_view name = argv[1];
        if (name == "repair")
            repair();
        else if (name == "moving-start")
            moving();
        else if (name == "updates")
            updates();
        else if (name == "resources")
            resources();
        else if (name == "composition")
            composition();
        else
            return 2;
        std::printf("PASS %.*s %s\n", int(algorithm.size()), algorithm.data(), argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "incremental comparison: %s\n", e.what());
        return 1;
    }
}
