// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <array>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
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
    uint32_t exhaustion{rgnSearchSourceReady}, evaluationStatus{rgnSearchSourceReady};
    double heuristic{};
    std::function<void()> onExhaustion;
    bool workFailure{}, memoryFailure{}, throwing{}, badGoal{}, reenter{}, metadataThrow{},
        invalidEmit{}, secondGoal{};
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
                *output = {state < graph.edges.size() ? graph.evaluationStatus
                                                      : rgnSearchSourceInvalid,
                           graph.badGoal                                      ? 2U
                           : (state == 1 || (graph.secondGoal && state == 2)) ? 1U
                                                                              : 0U,
                           graph.heuristic};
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
            [](void* user) {
                auto& graph = *static_cast<Graph*>(user);
                if (graph.onExhaustion)
                    graph.onExhaustion();
                return graph.exhaustion;
            }};
    }
};
struct Query {
    Graph& graph;
    RgnSearchOpenInput input;
    RgnSearchQuery* handle{};
    RgnSearchRegistry* registry{};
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
        const auto result = registry ? rgnSearchOpenWithRegistry(registry, &input, &handle, &report)
                                     : rgnSearchOpen(&input, &handle, &report);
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
// Explicit fixture extension: exact one-hop stars whose neighbors are all goals.
// A non-goal neighbor is Unsupported, never claimed optimal/noPath. No builtin
// search algorithm is duplicated in the adapter or this limited test extension.
struct Factory {
    RgnSearchRegistry* registry{};
    unsigned created{}, advanced{}, copied{}, cancelled{}, destroyed{};
    uint64_t token{};
    bool workFailure{}, memoryFailure{}, throwing{}, throwCreate{}, throwDestroy{}, badReport{},
        badPath{}, overexpand{}, eager{}, inspectExhaustion{};
    struct State {
        Factory* factory;
        RgnSearchFactoryInput input;
        std::array<RgnSearchTransition, 2> edges{};
        uint64_t count{}, choice{};
    };
    static RgnStatus collect(void* user, uint64_t token, const RgnSearchTransition* edge) {
        auto& state = *static_cast<State*>(user);
        require(rgnSearchConsume(token, 1) == rgnReady, "consumer's own scoped credits");
        if (state.count == state.edges.size())
            return rgnUnsupported;
        state.edges[state.count++] = *edge;
        return rgnReady;
    }
    RgnSearchAlgorithmDefinition definition() {
        return {
            this,
            [](void* user,
               uint64_t token,
               const RgnSearchFactoryInput* input,
               void** output,
               RgnSearchReport* report) {
                auto& factory = *static_cast<Factory*>(user);
                ++factory.created;
                report->statistics.states = 1;
                factory.token = token;
                require(rgnSearchRegistryDestroy(factory.registry) == rgnReentrant,
                        "factory roots pinned during callback");
                void* memory{};
                const auto status =
                    rgnSearchWorkspaceAllocate(token, sizeof(State), alignof(State), &memory);
                if (status != rgnReady)
                    return status;
                *output = std::construct_at(static_cast<State*>(memory), State{&factory, *input});
                if (factory.throwCreate)
                    throw std::runtime_error("partial create");
                if (factory.eager)
                    return factory.definition().advance(*output, token, 1, report);
                return RgnStatus{rgnReady};
            },
            [](void* user, uint64_t token, uint64_t steps, RgnSearchReport* output) {
                auto& state = *static_cast<State*>(user);
                auto& factory = *state.factory;
                ++factory.advanced;
                factory.token = token;
                require(steps > 0 && rgnSearchRegistryDestroy(factory.registry) == rgnReentrant,
                        "active algorithm borrow");
                if (factory.throwing)
                    throw std::runtime_error("algorithm callback");
                if (factory.workFailure)
                    (void)rgnSearchConsume(token, UINT64_MAX);
                if (factory.memoryFailure) {
                    void* memory{};
                    (void)rgnSearchWorkspaceAllocate(token, UINT64_C(1) << 30, 8, &memory);
                }
                uint32_t source{};
                const auto expanded =
                    rgnSearchSourceExpand(token, state.input.initial, collect, &state, &source);
                if (factory.overexpand)
                    (void)rgnSearchSourceExpand(
                        token, state.input.initial, collect, &state, &source);
                if (expanded != rgnReady && !factory.workFailure && !factory.memoryFailure)
                    return expanded;
                output->revision = state.input.revision;
                if (factory.inspectExhaustion) {
                    const auto status = rgnSearchSourceExhaustion(token, &source);
                    if (status != rgnReady)
                        return status;
                }
                output->status = state.count ? rgnSearchFound : rgnSearchNoPath;
                output->pathSize = state.count ? 2 : 0;
                output->statistics.states =
                    factory.badReport ? state.input.limits.maximumStates + 1 : state.count + 1;
                for (uint64_t i = 0; i < state.count; ++i) {
                    RgnSearchEvaluation target{};
                    const auto result =
                        rgnSearchSourceEvaluate(token, state.edges[i].target, &target);
                    if (result != rgnReady)
                        return result;
                    if (!target.goal)
                        return RgnStatus{rgnUnsupported};
                    if (state.edges[i].cost < state.edges[state.choice].cost)
                        state.choice = i;
                }
                output->cost = state.count ? state.edges[state.choice].cost : 0;
                return RgnStatus{rgnReady};
            },
            [](void* user, uint64_t token, RgnSearchPathStep* output, uint64_t count) {
                auto& state = *static_cast<State*>(user);
                ++state.factory->copied;
                require(count == 2 && rgnSearchConsume(token, 1) == rgnReady,
                        "copy's original grant");
                const auto edge = state.edges[state.choice];
                output[0] = {state.factory->badPath ? UINT64_MAX : state.input.initial, 0, 0, 0, 0};
                output[1] = {edge.target, edge.action, edge.cost, 1, 0};
                return RgnStatus{rgnReady};
            },
            [](void* user) {
                ++static_cast<State*>(user)->factory->cancelled;
                return RgnStatus{rgnReady};
            },
            [](void* user) {
                auto* state = static_cast<State*>(user);
                auto& factory = *state->factory;
                ++factory.destroyed;
                std::destroy_at(state);
                if (factory.throwDestroy)
                    throw std::runtime_error("nonthrowing destruction violated");
            }};
    }
};
struct Registry {
    RgnSearchRegistry* handle{};
    RgnSearchRegistryReport report{};
    Factory& factory;
    explicit Registry(Factory& value) : factory(value) {
        const RgnSearchRegistryInput input{2, 128, 4096};
        require(rgnSearchRegistryCreate(&input, &handle, &report) == rgnReady, "registry creation");
        factory.registry = handle;
        const auto definition = factory.definition();
        require(rgnSearchRegistryAdd(handle, {"host.onehop", 11}, &definition, &report) == rgnReady,
                "register full solver factory");
    }
    ~Registry() {
        if (handle)
            require(rgnSearchRegistryDestroy(handle) == rgnReady, "registry closes after queries");
    }
};
void registrySearch() {
    Factory factory;
    Registry registry(factory);
    for (const auto key : {"host.onehop", "rgn.astar", "rgn.dijkstra"}) {
        Graph graph;
        graph.secondGoal = true;
        Query query(graph, key);
        query.registry = registry.handle;
        require(
            query.open() == rgnReady
                && (std::string_view(key) != "host.onehop" || query.report.statistics.states == 1)
                && query.run() == rgnReady && query.report.cost == 1,
            "custom/native solver on the same source");
        std::array<RgnSearchPathStep, 2> path{};
        uint64_t count{};
        require(rgnSearchQueryCopyPath(query.handle, path.data(), 2, &count, &query.report)
                        == rgnReady
                    && count == 2 && path[1].state == 2 && path[1].action == 102,
                "native IDs/actions through custom query");
    }
    require(factory.created == 1 && factory.advanced == 1 && factory.copied == 1
                && factory.destroyed == 1,
            "builtin keys do not call the registered factory");
    Graph partial;
    partial.edges[0].clear();
    partial.exhaustion = rgnSearchSourceMissingData;
    Query missing(partial, "host.onehop");
    missing.registry = registry.handle;
    require(missing.open() == rgnReady && missing.run() == rgnMissingData,
            "extension cannot turn partial exhaustion into noPath");
}
void registryValidity() {
    for (int failure = 0; failure < 4; ++failure) {
        Factory factory;
        Registry registry(factory);
        Graph graph;
        graph.secondGoal = failure != 3;
        factory.badReport = failure == 0;
        factory.throwing = failure == 1;
        factory.overexpand = failure == 2;
        Query query(graph, "host.onehop");
        query.registry = registry.handle;
        require(query.open() == rgnReady
                    && query.run()
                           == (failure == 1   ? rgnCallbackFailure
                               : failure == 3 ? rgnUnsupported
                                              : rgnInvalid),
                "malformed report, exception, over-slice or unsupported model");
        if (factory.overexpand)
            require(graph.expansions == 1, "extra expansion refused before source call");
    }
    {
        Factory factory;
        Registry registry(factory);
        Graph graph;
        graph.secondGoal = true;
        graph.evaluationStatus = rgnSearchSourceMissingData;
        graph.heuristic = std::numeric_limits<double>::quiet_NaN();
        Query query(graph, "host.onehop");
        query.registry = registry.handle;
        require(query.open() == rgnReady && query.run() == rgnMissingData,
                "refused source payload is not reinterpreted as numeric metadata");
    }
    {
        Factory factory;
        Registry registry(factory);
        Graph graph;
        graph.metadataThrow = true;
        Query query(graph, "host.onehop");
        query.registry = registry.handle;
        require(query.open() == rgnCallbackFailure && !query.handle && factory.created == 0,
                "invalid source provenance refused before factory callback");
    }
    Factory factory;
    Registry registry(factory);
    const auto definition = factory.definition();
    require(
        rgnSearchRegistryAdd(registry.handle, {"host.onehop", 11}, &definition, &registry.report)
                == rgnInvalid
            && registry.report.strategies == 1,
        "no key replacement");
    require(rgnSearchRegistryAdd(registry.handle, {"rgn.astar", 9}, &definition, &registry.report)
                == rgnInvalid,
            "integrated implementation not replaceable");
}
void registryResources() {
    for (bool memory : {false, true}) {
        Factory factory;
        Registry registry(factory);
        Graph graph;
        graph.secondGoal = true;
        factory.workFailure = !memory;
        factory.memoryFailure = memory;
        Query query(graph, "host.onehop");
        query.registry = registry.handle;
        require(query.open() == rgnReady && query.run() == (memory ? rgnMemoryLimit : rgnWorkLimit),
                "ignored native callback overdraw remains terminal");
    }
    Factory factory;
    Registry registry(factory);
    Graph graph;
    graph.secondGoal = true;
    Query query(graph, "host.onehop");
    query.registry = registry.handle;
    query.input.limits.maximumBytes = 0;
    require(query.open() == rgnReady && query.report.status == rgnSearchMemoryLimit
                && query.run() == rgnMemoryLimit && factory.advanced == 0,
            "factory workspace failure without invented success");
    RgnSearchRegistry* disabled{};
    RgnSearchRegistryReport report{};
    const RgnSearchRegistryInput caps{0, 0, 1};
    require(rgnSearchRegistryCreate(&caps, &disabled, &report) == rgnReady,
            "integrated-only registry");
    const auto definition = factory.definition();
    require(rgnSearchRegistryAdd(disabled, {"host.other", 10}, &definition, &report)
                    == rgnMemoryLimit
                && report.strategies == 0 && rgnSearchRegistryDestroy(disabled) == rgnReady,
            "setup cap without publication");
}
void registryOwnership() {
    for (bool duringCallback : {false, true}) {
        Factory factory;
        factory.inspectExhaustion = duringCallback;
        Registry registry(factory);
        Graph graph;
        graph.edges[0].clear();
        unsigned metadataCalls{};
        graph.onExhaustion = [&] {
            ++metadataCalls;
            RgnSearchEvaluation value{123, 0, 0};
            require(rgnSearchSourceEvaluate(factory.token, 0, &value)
                        == (duringCallback ? rgnInvalid : rgnStale),
                    "source metadata cannot recursively use the active/retired algorithm lease");
        };
        Query query(graph, "host.onehop");
        query.registry = registry.handle;
        require(query.open() == rgnReady && query.run() == (duringCallback ? rgnInvalid : rgnNoPath)
                    && metadataCalls == 1 && graph.evaluations == 0,
                "lease ends at callback return, before native exhaustion validation");
    }
    Factory factory;
    Registry registry(factory);
    Graph graph;
    graph.secondGoal = true;
    {
        Query first(graph, "host.onehop");
        first.registry = registry.handle;
        Query second(graph, "host.onehop");
        second.registry = registry.handle;
        require(first.open() == rgnReady && second.open() == rgnReady && factory.created == 2,
                "factory creates isolated query state");
        require(rgnSearchRegistryDestroy(registry.handle) == rgnAuthorityUnresolved,
                "callbacks retained by two queries");
        RgnStatus foreign{};
        RgnSearchRegistryReport untouched{};
        untouched.strategies = 123;
        std::thread thread(
            [&] { foreign = rgnSearchRegistryInspect(registry.handle, &untouched); });
        thread.join();
        require(foreign == rgnWrongThread && untouched.strategies == 123,
                "registry thread confinement");
        require(first.run() == rgnReady && second.run() == rgnReady, "independent advances");
        RgnSearchEvaluation output{123, 0, 0};
        require(rgnSearchSourceEvaluate(factory.token, 0, &output) == rgnStale
                    && output.status == 123,
                "expired algorithm source borrow");
    }
    require(factory.destroyed == 2, "each state destroyed exactly once");
    factory.throwCreate = true;
    {
        Query failed(graph, "host.onehop");
        failed.registry = registry.handle;
        require(failed.open() == rgnReady && failed.report.status == rgnSearchCallbackFailure,
                "partial create is a terminal query refusal");
    }
    require(factory.destroyed == 3, "partial published userdata cleaned exactly once");
    factory.throwCreate = false;
    factory.throwDestroy = true;
    {
        Query retiring(graph, "host.onehop");
        retiring.registry = registry.handle;
        require(retiring.open() == rgnReady, "retirement owner");
    }
    require(rgnSearchRegistryInspect(registry.handle, &registry.report) == rgnReady
                && registry.report.retirementFailures == 1,
            "nonthrowing destruction violation recorded without retry");
}
void registryPublication() {
    {
        Factory eager;
        eager.eager = true;
        Registry registry(eager);
        Graph graph;
        graph.secondGoal = true;
        Query query(graph, "host.onehop");
        query.registry = registry.handle;
        require(query.open() == rgnReady && query.report.status == rgnSearchFound
                    && query.report.statistics.states == 3 && eager.advanced == 1,
                "initial snapshot can publish a real setup result without a report callback");
        require(query.run() == rgnReady && eager.advanced == 1,
                "terminal setup result does not restart");
    }
    Factory factory;
    Registry registry(factory);
    Graph graph;
    graph.secondGoal = true;
    Query query(graph, "host.onehop");
    query.registry = registry.handle;
    require(query.open() == rgnReady && query.run() == rgnReady, "found for custom copy");
    factory.badPath = true;
    std::array<RgnSearchPathStep, 2> output{};
    output[0].state = 55;
    output[1].state = 77;
    uint64_t count{};
    require(rgnSearchQueryCopyPath(query.handle, output.data(), 2, &count, &query.report)
                    == rgnInvalid
                && query.report.status == rgnSearchInvalidSource && output[0].state == 55
                && output[1].state == 77,
            "malformed custom path never partially published");
    Query cancelled(graph, "host.onehop");
    cancelled.registry = registry.handle;
    require(cancelled.open() == rgnReady
                && rgnSearchQueryCancel(cancelled.handle, &cancelled.report) == rgnReady
                && cancelled.run() == rgnCancelled && factory.cancelled == 1,
            "custom cancellation is explicit and terminal");
}

}
int main(int argc, char** argv) {
    if (argc < 2 || argc > 3)
        return 2;
    const std::string_view category = argv[1];
    if (argc == 3) {
        if (std::string_view(argv[2]) != "registry")
            return 2;
        if (category == "search")
            registrySearch();
        else if (category == "validity")
            registryValidity();
        else if (category == "resources")
            registryResources();
        else if (category == "ownership")
            registryOwnership();
        else if (category == "publication")
            registryPublication();
        else
            return 2;
        return 0;
    }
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
