// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <vector>

namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Graph {
    RgnRevision revision{4101, 1};
    std::array<std::vector<RgnSearchTransition>, 3> edges{
        {{{1, 101, 3, 0, 0}, {2, 102, 1, 0, 0}}, {}, {{1, 201, 1, 0, 0}}}};
    uint64_t token{};
    RgnSearchQuery* query{};
    uint32_t exhaustion{rgnSearchSourceReady};
    bool workFailure{}, memoryFailure{}, throwing{}, badGoal{}, reenter{}, metadataThrow{},
        invalidEmit{};
    unsigned evaluations{}, expansions{};
    RgnSearchSpace source() {
        return {
            this,
            [](void* user) {
                auto& graph = *static_cast<Graph*>(user);
                if (graph.metadataThrow)
                    throw std::runtime_error("revision callback");
                return graph.revision;
            },
            [](void* user, uint64_t token, uint64_t state, RgnSearchEvaluation* output) {
                auto& graph = *static_cast<Graph*>(user);
                graph.token = token;
                ++graph.evaluations;
                if (graph.throwing)
                    throw std::runtime_error("evaluate callback");
                uint64_t remaining{};
                require(rgnSearchRemaining(token, &remaining) == rgnReady && remaining,
                        "original native grant in source callback");
                if (graph.reenter) {
                    graph.reenter = false;
                    require(rgnSearchQueryDestroy(graph.query) == rgnReentrant,
                            "destroy in callback");
                    RgnSearchQuery* sentinel = reinterpret_cast<RgnSearchQuery*>(1);
                    RgnSearchReport report{};
                    report.pathSize = 123;
                    require(rgnSearchOpen(
                                reinterpret_cast<const RgnSearchOpenInput*>(1), &sentinel, &report)
                                    == rgnReentrant
                                && sentinel == reinterpret_cast<RgnSearchQuery*>(1)
                                && report.pathSize == 123,
                            "reentry rejected before inputs and outputs");
                }
                if (graph.workFailure)
                    (void)rgnSearchConsume(token, UINT64_MAX);
                if (graph.memoryFailure) {
                    void* scratch{};
                    (void)rgnSearchScratchAllocate(token, UINT64_C(1) << 30, 8, &scratch);
                } else {
                    void* scratch{};
                    require(rgnSearchScratchAllocate(token, 16, 8, &scratch) == rgnReady && scratch,
                            "bounded callback scratch");
                }
                if (graph.invalidEmit) {
                    RgnSearchTransition edge{1, 100, 1, 0, 0};
                    (void)rgnSearchEmit(token, &edge);
                }
                *output = {state < graph.edges.size() ? rgnSearchSourceReady
                                                      : rgnSearchSourceInvalid,
                           graph.badGoal ? 2U
                           : state == 1  ? 1U
                                         : 0U,
                           0};
                return RgnStatus{rgnReady};
            },
            [](void* user, uint64_t token, uint64_t state, uint32_t* output) {
                auto& graph = *static_cast<Graph*>(user);
                ++graph.expansions;
                graph.token = token;
                if (state >= graph.edges.size())
                    return RgnStatus{rgnInvalid};
                for (const auto& edge : graph.edges[state])
                    if (rgnSearchEmit(token, &edge) != rgnReady)
                        break;
                *output = rgnSearchSourceReady;
                return RgnStatus{rgnReady};
            },
            [](void* user) { return static_cast<Graph*>(user)->exhaustion; }};
    }
};
struct Query {
    Graph& graph;
    RgnSearchOpenInput input;
    RgnSearchQuery* handle{};
    RgnSearchReport report{};
    explicit Query(Graph& source, std::string_view key)
        : graph(source), input{{key.data(), key.size()},
                               source.source(),
                               0,
                               100000,
                               {64, 256, 1 << 20},
                               128,
                               1 << 16} {}
    ~Query() {
        if (handle)
            require(rgnSearchQueryDestroy(handle) == rgnReady, "destroy query");
    }
    RgnStatus open() {
        const auto result = rgnSearchOpen(&input, &handle, &report);
        graph.query = handle;
        return result;
    }
    RgnStatus run(uint64_t slice = 1) {
        for (unsigned i = 0; i < 16; ++i) {
            const auto result = rgnSearchQueryAdvance(handle, slice, &report);
            if (result != rgnPlanning)
                return result;
        }
        throw std::runtime_error("bounded fixture did not terminate");
    }
};
void search() {
    for (const auto key : {"rgn.astar", "rgn.dijkstra"}) {
        Graph graph;
        Query query(graph, key);
        require(query.open() == rgnReady && query.handle
                    && query.report.status == rgnSearchInProgress,
                "native query created without executing source");
        require(graph.evaluations == 0, "opening is not a search advance");
        require(rgnSearchQueryAdvance(query.handle, 0, &query.report) == rgnPlanning
                    && graph.evaluations == 0,
                "zero expansion slice does not spend algorithm work");
        require(query.run() == rgnReady && query.report.status == rgnSearchFound
                    && query.report.pathSize == 3 && query.report.cost == 2
                    && graph.expansions == 2,
                "same native optimal A*/Dijkstra path through all neighbors");
        std::array<RgnSearchPathStep, 3> path{};
        uint64_t count{};
        require(
            rgnSearchQueryCopyPath(query.handle, path.data(), path.size(), &count, &query.report)
                    == rgnReady
                && count == 3 && path[0].state == 0 && !path[0].hasAction && path[0].cost == 0
                && path[1].state == 2 && path[1].action == 102 && path[1].cost == 1
                && path[2].state == 1 && path[2].action == 201 && path[2].cost == 2,
            "copied revision-scoped IDs/actions and native costs");
        Graph absent;
        absent.edges[0].clear();
        absent.edges[2].clear();
        Query noPath(absent, key);
        require(noPath.open() == rgnReady && noPath.run() == rgnNoPath
                    && noPath.report.status == rgnSearchNoPath,
                "complete source proves noPath");
        Graph partial;
        partial.edges[0].clear();
        partial.exhaustion = rgnSearchSourceMissingData;
        Query missing(partial, key);
        require(missing.open() == rgnReady && missing.run() == rgnMissingData
                    && missing.report.status == rgnSearchMissingData,
                "partial source never proves noPath");
    }
}
void validity() {
    for (int failure = 0; failure < 5; ++failure) {
        Graph graph;
        Query query(graph, "rgn.astar");
        if (failure == 0)
            graph.badGoal = true;
        if (failure == 1)
            graph.edges[0][0].cost = std::numeric_limits<double>::quiet_NaN();
        if (failure == 2)
            graph.throwing = true;
        if (failure == 3)
            graph.invalidEmit = true;
        if (failure == 4)
            graph.reenter = true;
        require(query.open() == rgnReady, "validity opening");
        const auto status = query.run();
        require(status
                    == (failure == 2   ? rgnCallbackFailure
                        : failure == 4 ? rgnReady
                                       : rgnInvalid),
                "bad values/exception/refused service or guarded reentry");
    }
    Graph graph;
    Query query(graph, "missing.strategy");
    require(query.open() == rgnUnsupported && !query.handle, "no fallback for unknown key");
    query.input.strategy = {"rgn.astar", 9};
    query.input.maximumKeyBytes = 8;
    require(query.open() == rgnInvalid && !query.handle, "key cap enforced");
    query.input.maximumKeyBytes = 128;
    graph.metadataThrow = true;
    require(query.open() == rgnCallbackFailure && !query.handle
                && query.report.status == rgnSearchCallbackFailure,
            "metadata exception before publication");
}
void resources() {
    for (int failure = 0; failure < 5; ++failure) {
        Graph graph;
        Query query(graph, "rgn.astar");
        if (failure == 0)
            graph.workFailure = true;
        if (failure == 1)
            graph.memoryFailure = true;
        if (failure == 2)
            query.input.limits.maximumStates = 1;
        if (failure == 3)
            query.input.limits.maximumQueuedEntries = 1;
        if (failure == 4)
            query.input.limits.maximumBytes = 0;
        require(query.open() == rgnReady, "resource-limited owner");
        const auto status = query.run();
        require(status == (failure == 0 ? rgnWorkLimit : rgnMemoryLimit), "native bound refusal");
        require(query.report.status
                    == (failure == 0   ? rgnSearchWorkLimit
                        : failure == 2 ? rgnSearchStateLimit
                        : failure == 3 ? rgnSearchFrontierLimit
                                       : rgnSearchMemoryLimit),
                "state/frontier/workspace causes remain distinct");
    }
    Graph graph;
    Query noWork(graph, "rgn.astar");
    noWork.input.work = 0;
    require(noWork.open() == rgnWorkLimit && !noWork.handle, "setup consumes original work");
}
void ownership() {
    Graph graph;
    Query query(graph, "rgn.astar");
    require(query.open() == rgnReady, "ownership opening");
    RgnSearchReport untouched{};
    untouched.pathSize = 77;
    RgnStatus foreign{};
    std::thread worker([&] { foreign = rgnSearchQueryAdvance(query.handle, 1, &untouched); });
    worker.join();
    require(foreign == rgnWrongThread && untouched.pathSize == 77 && graph.evaluations == 0,
            "foreign thread refuses before outputs/source");
    require(query.run() == rgnReady, "owner remains usable");
    uint64_t remaining = 999;
    require(rgnSearchRemaining(graph.token, &remaining) == rgnStale && remaining == 999,
            "source credit token expired without touching output");
    void* pointer = reinterpret_cast<void*>(1);
    require(rgnSearchScratchAllocate(graph.token, 8, 8, &pointer) == rgnStale
                && pointer == reinterpret_cast<void*>(1),
            "expired scratch cannot escape scope");
    Graph moving;
    Query changed(moving, "rgn.dijkstra");
    require(changed.open() == rgnReady
                && rgnSearchQueryAdvance(changed.handle, 1, &changed.report) == rgnPlanning,
            "slice before revision change");
    ++moving.revision.revision;
    require(changed.run() == rgnStale && changed.report.status == rgnSearchStale,
            "no continuation on mutated source");
    Graph stopped;
    Query cancelled(stopped, "rgn.astar");
    require(cancelled.open() == rgnReady
                && rgnSearchQueryCancel(cancelled.handle, &cancelled.report) == rgnReady
                && cancelled.run() == rgnCancelled && stopped.evaluations == 0,
            "explicit cancellation stays terminal");
}
void publication() {
    for (int failure = 0; failure < 4; ++failure) {
        Graph graph;
        Query query(graph, "rgn.astar");
        if (failure == 1)
            query.input.maximumOutputBytes = 0;
        if (failure == 2) {
            Graph measureGraph;
            Query measure(measureGraph, "rgn.astar");
            require(measure.open() == rgnReady && measure.run() == rgnReady,
                    "measure original grant");
            query.input.work = measure.report.statistics.work;
        }
        require(query.open() == rgnReady && query.run() == rgnReady, "found before copy refusal");
        if (failure == 3)
            ++graph.revision.revision;
        std::array<RgnSearchPathStep, 3> path{};
        for (auto& step : path)
            step.state = UINT64_MAX;
        const auto before = path;
        uint64_t count{};
        const auto work = query.report.statistics.work;
        const auto result = rgnSearchQueryCopyPath(
            query.handle, path.data(), failure == 0 ? 2 : 3, &count, &query.report);
        require(result
                        == (failure == 0   ? rgnRefused
                            : failure == 1 ? rgnMemoryLimit
                            : failure == 2 ? rgnWorkLimit
                                           : rgnStale)
                    && count == 3 && std::memcmp(path.data(), before.data(), sizeof(path)) == 0,
                "copy refusal is atomic");
        if (failure == 0)
            require(query.report.statistics.work == work, "small capacity spends no copy credits");
    }
}
}
int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    const std::string_view category = argv[1];
    if (category == "search")
        search();
    else if (category == "validity")
        validity();
    else if (category == "resources")
        resources();
    else if (category == "ownership")
        ownership();
    else if (category == "publication")
        publication();
    else
        return 2;
}
