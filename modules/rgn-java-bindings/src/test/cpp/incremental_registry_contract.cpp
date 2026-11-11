// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/incremental_fixture.h"
#include <new>
namespace {
using namespace rgn_test::incremental;
struct Factory {
    std::vector<std::string> targets{"rgn.lpastar"};
    unsigned created{}, advanced{}, mutated{}, destroyed{}, arcs{}, cancelled{};
    uint64_t token{};
    bool throwMutate{}, ownWork{}, pendingWork{}, badSteps{}, replaceOnMutation{}, copyRelease{};
    bool late{}, eager{}, inspectGraph{}, overSlice{}, rejectBefore{}, rejectAfter{}, omitSecond{};
    bool badSnapshot{}, badCopy{}, copyAdvance{}, throwCreate{}, throwAdvance{}, failDestroy{},
        failCancel{};
    std::function<void(uint64_t)> duringAdvance;
    struct State {
        Factory* owner;
        RgnIncrementalFactoryInput input;
        std::array<uint64_t, 2> ids{};
        std::array<RgnIncrementalReport, 2> reports{};
        unsigned turn{};
        bool replaced{};
        uint64_t ownSteps{}, ownExpansions{}, pending{};
    };
    static RgnIncrementalAlgorithmSnapshot snapshot(const State& state) {
        auto output = state.reports[0].search;
        output.revision = state.input.request.revision;
        bool found = true, noPath = false;
        output.statistics.states = 0;
        output.statistics.queued = 0;
        output.statistics.staleEntries = 0;
        for (std::size_t i = 0; i < state.owner->targets.size(); ++i) {
            const auto& child = state.reports[i].search;
            found &= child.status == rgnSearchFound;
            noPath |= child.status == rgnSearchNoPath;
            output.statistics.states += child.statistics.states;
            output.statistics.queued += child.statistics.queued;
            output.statistics.staleEntries += child.statistics.staleEntries;
        }
        output.status = found ? rgnSearchFound : noPath ? rgnSearchNoPath : rgnSearchInProgress;
        if (!found) {
            output.pathSize = 0;
            output.cost = 0;
        }
        if (state.owner->badSnapshot)
            output.statistics.states = UINT64_MAX;
        return {output, state.ownSteps, state.ownExpansions, state.pending};
    }
    static RgnStatus children(State& state, uint64_t token) {
        auto limits = state.input.limits;
        limits.maximumStates /= state.owner->targets.size();
        limits.maximumQueuedEntries /= state.owner->targets.size();
        for (std::size_t i = 0; i < state.owner->targets.size(); ++i) {
            std::string_view key = state.owner->targets[i];
            if (state.replaced)
                key = "rgn.dstarlite";
            auto code = rgnIncrementalDelegateCreate(
                token, {key.data(), key.size()}, &limits, &state.ids[i], &state.reports[i]);
            if (code != rgnReady)
                return code;
            if (state.owner->eager) {
                code = rgnIncrementalDelegateAdvance(token, state.ids[i], 1, &state.reports[i]);
                if (code != rgnReady)
                    return code;
            }
        }
        return rgnReady;
    }
    RgnIncrementalAlgorithmDefinition definition() {
        return {
            this,
            [](void* user,
               uint64_t token,
               const RgnIncrementalFactoryInput* input,
               void** state,
               RgnIncrementalAlgorithmSnapshot* output) {
                auto& self = *static_cast<Factory*>(user);
                ++self.created;
                self.token = token;
                require(!self.targets.empty() && self.targets.size() <= 2,
                        "fixture uses at most two children");
                void* memory{};
                auto code =
                    rgnSearchWorkspaceAllocate(token, sizeof(State), alignof(State), &memory);
                if (code != rgnReady)
                    return code;
                auto* value = new (memory) State{&self, *input};
                *state = value;
                if (self.throwCreate)
                    throw std::runtime_error("partial create");
                if (self.inspectGraph) {
                    RgnSearchPresence present{};
                    RgnSearchBound bound{};
                    require(rgnIncrementalGraphPresence(token, input->request.initial, &present)
                                    == rgnReady
                                && present.present,
                            "presence view");
                    require(rgnIncrementalGraphEstimate(
                                token, input->request.initial, input->request.terminal, &bound)
                                    == rgnReady
                                && bound.value == 0,
                            "bound view");
                    uint32_t status{};
                    require(rgnIncrementalGraphArcs(
                                token,
                                0,
                                rgnSearchOutgoing,
                                [](void* user, uint64_t token, const RgnSearchArc* arc) {
                                    auto& factory = *static_cast<Factory*>(user);
                                    ++factory.arcs;
                                    require(arc->from == 0, "outgoing original orientation");
                                    uint64_t work{};
                                    require(rgnSearchRemaining(token, &work) == rgnReady,
                                            "consumer borrow token");
                                    void* workspace{};
                                    require(
                                        rgnSearchWorkspaceAllocate(
                                            token, sizeof(uint64_t), alignof(uint64_t), &workspace)
                                            == rgnReady,
                                        "consumer shares parent workspace quota");
                                    *static_cast<uint64_t*>(workspace) = 73;
                                    require(*static_cast<uint64_t*>(workspace) == 73,
                                            "consumer workspace is usable");
                                    return RgnStatus(rgnReady);
                                },
                                &self,
                                &status)
                                == rgnReady,
                            "outgoing view");
                    require(rgnIncrementalGraphArcs(
                                token,
                                3,
                                rgnSearchIncoming,
                                [](void* user, uint64_t, const RgnSearchArc* arc) {
                                    ++static_cast<Factory*>(user)->arcs;
                                    require(arc->from == 1 && arc->target == 3 && arc->cost == 0,
                                            "incoming original orientation");
                                    return RgnStatus(rgnReady);
                                },
                                &self,
                                &status)
                                == rgnReady,
                            "incoming view");
                }
                if (!self.late) {
                    code = children(*value, token);
                    if (code != rgnReady)
                        return code;
                }
                *output = snapshot(*value);
                return RgnStatus(rgnReady);
            },
            [](void* state,
               uint64_t token,
               uint64_t steps,
               RgnIncrementalAlgorithmSnapshot* output) {
                auto& value = *static_cast<State*>(state);
                auto& self = *value.owner;
                self.token = token;
                ++self.advanced;
                if (self.throwAdvance)
                    throw std::runtime_error("advance");
                if (self.duringAdvance)
                    self.duringAdvance(token);
                if (!value.ids[0]) {
                    auto code = children(value, token);
                    if (code != rgnReady)
                        return code;
                }
                uint64_t remaining{};
                require(rgnIncrementalRemainingSteps(token, &remaining) == rgnReady,
                        "remaining slice");
                auto available = std::min(steps, remaining);
                if (available && (value.pending || (self.ownWork && value.ownSteps == 0))) {
                    auto code = rgnSearchConsume(token, 1);
                    if (code != rgnReady)
                        return code;
                    ++value.ownSteps;
                    if (value.pending)
                        --value.pending;
                    else
                        ++value.ownExpansions;
                    --available;
                }
                auto selected = value.turn++ % self.targets.size();
                auto code = rgnIncrementalDelegateAdvance(token,
                                                          value.ids[selected],
                                                          self.overSlice ? steps + 1 : available,
                                                          &value.reports[selected]);
                if (code != rgnReady)
                    return code;
                *output = snapshot(value);
                if (self.badSteps)
                    output->ownSteps += steps + 1;
                return RgnStatus(rgnReady);
            },
            [](void* state,
               uint64_t token,
               const RgnIncrementalMutationInput* input,
               RgnIncrementalAlgorithmUpdate* output) {
                auto& value = *static_cast<State*>(state);
                auto& self = *value.owner;
                self.token = token;
                ++self.mutated;
                if (self.throwMutate)
                    throw std::runtime_error("mutate");
                if (self.rejectBefore) {
                    output->status = rgnIncrementalRefused;
                    output->problem = rgnSearchUnsupported;
                    return RgnStatus(rgnReady);
                }
                if (self.replaceOnMutation && input->operation == rgnIncrementalUpdateOperation
                    && !value.replaced) {
                    for (auto id : value.ids)
                        if (id) {
                            auto code = rgnIncrementalDelegateRelease(token, id);
                            if (code != rgnReady)
                                return code;
                        }
                    value.input.request = input->request;
                    value.input.graph = input->graph;
                    value.replaced = true;
                    value.ownSteps = 0;
                    value.ownExpansions = 0;
                    auto code = children(value, token);
                    if (code != rgnReady)
                        return code;
                    output->status = rgnIncrementalAccepted;
                    output->problem = rgnSearchInProgress;
                    output->snapshot = snapshot(value);
                    return RgnStatus(rgnReady);
                }
                for (uint64_t i = 0; i < input->changedStates; ++i) {
                    uint64_t changed{};
                    require(rgnIncrementalChangedState(token, i, &changed) == rgnReady
                                && changed <= 3,
                            "immutable change view");
                }
                for (std::size_t i = 0; i < self.targets.size(); ++i) {
                    if (i && self.omitSecond)
                        break;
                    RgnIncrementalUpdateReport result{};
                    auto code = rgnIncrementalDelegateMutate(token, value.ids[i], &result);
                    if (code != rgnReady)
                        return code;
                    output->status = result.status;
                    output->problem = result.problem;
                    if (result.status != rgnIncrementalAccepted)
                        return RgnStatus(rgnReady);
                    value.reports[i] = result.current;
                }
                value.ownSteps = 0;
                value.ownExpansions = 0;
                value.pending = self.pendingWork ? input->changedStates : 0;
                value.input.request = input->request;
                value.input.graph = input->graph;
                output->snapshot = snapshot(value);
                if (self.rejectAfter) {
                    output->status = rgnIncrementalRefused;
                    output->problem = rgnSearchUnsupported;
                }
                return RgnStatus(rgnReady);
            },
            [](void* state, uint64_t token, RgnSearchPathStep* path, uint64_t capacity) {
                auto& value = *static_cast<State*>(state);
                auto& self = *value.owner;
                self.token = token;
                if (self.copyRelease)
                    (void)rgnIncrementalDelegateRelease(token, value.ids[0]);
                if (self.copyAdvance) {
                    RgnIncrementalReport ignored{};
                    (void)rgnIncrementalDelegateAdvance(token, value.ids[0], 1, &ignored);
                }
                RgnIncrementalReport report{};
                uint64_t count{};
                auto code = rgnIncrementalDelegateCopy(
                    token, value.ids[0], path, capacity, &count, &report);
                if (code == rgnReady && self.badCopy)
                    path[0].state = 99;
                return code;
            },
            [](void* state) {
                auto& self = *static_cast<State*>(state)->owner;
                ++self.cancelled;
                return RgnStatus(self.failCancel ? rgnCallbackFailure : rgnReady);
            },
            [](void* state) {
                auto* value = static_cast<State*>(state);
                auto& self = *value->owner;
                ++self.destroyed;
                value->~State();
                return RgnStatus(self.failDestroy ? rgnCallbackFailure : rgnReady);
            },
            rgnIncrementalMovingStart | rgnIncrementalCanRefresh,
            0};
    }
};
struct Registry {
    RgnIncrementalRegistry* value{};
    RgnSearchRegistryReport report{};
    Registry(uint64_t children = 8, uint64_t depth = 4, uint64_t keys = 128) {
        const RgnSearchRegistryInput input{8, 1024, 100000};
        const RgnSearchDelegationLimits limits{children, depth, keys};
        require(rgnIncrementalRegistryCreate(&input, &limits, &value, &report) == rgnReady && value,
                "registry create");
    }
    ~Registry() {
        if (value)
            (void)rgnIncrementalRegistryDestroy(value);
    }
    void add(std::string_view key, Factory& factory) {
        auto definition = factory.definition();
        require(rgnIncrementalRegistryAdd(value, {key.data(), key.size()}, &definition, &report)
                    == rgnReady,
                "register factory");
    }
};
void composition() {
    for (auto algorithm : {"rgn.lpastar", "rgn.dstarlite", "rgn.dstar"}) {
        Graph graph, next;
        next.revision.revision = 2;
        next.edges.erase(next.edges.begin() + 2);
        Factory outer, inner;
        outer.targets = {"host.inner"};
        inner.targets = {algorithm};
        outer.inspectGraph = true;
        Registry registry;
        registry.add("host.outer", outer);
        registry.add("host.inner", inner);
        {
            Query query(input(graph, "host.outer"), registry.value);
            require(rgnIncrementalRegistryDestroy(registry.value) == rgnAuthorityUnresolved,
                    "live registry retained");
            require(query.finish().search.cost == 2 && copy(query).size() == 4 && outer.arcs == 3,
                    "nested native path and graph views");
            auto batch = changes();
            auto source = next.source();
            RgnIncrementalRequest request{0, 3, {502, 2}};
            RgnIncrementalUpdateReport updated{};
            require(
                rgnIncrementalUpdate(query.value, &source, batch.get(), &request, 1000000, &updated)
                        == rgnReady
                    && updated.status == rgnIncrementalAccepted,
                "nested repair accepted");
            query.report = updated.current;
            batch.reset();
            require(query.finish().search.cost == 3 && copy(query).size() == 3,
                    "nested native repaired path");
            request.initial = 2;
            request.revision.revision = 3;
            auto code = rgnIncrementalReanchor(query.value, &request, 1000000, &updated);
            if (std::string_view(algorithm) == "rgn.lpastar")
                require(code == rgnUnsupported, "LPA capability refusal");
            else {
                require(code == rgnReady, "native moving anchor");
                query.report = updated.current;
                query.finish(rgnSearchNoPath);
            }
        }
        require(outer.created == 1 && outer.destroyed == 1 && inner.created == 1
                    && inner.destroyed == 1,
                "nested retirement once");
    }
    Graph graph, next;
    next.revision.revision = 2;
    next.edges.erase(next.edges.begin() + 2);
    Factory portfolio;
    portfolio.targets = {"rgn.dstarlite", "rgn.dstar"};
    Registry registry;
    registry.add("host.both", portfolio);
    Query query(input(graph, "host.both"), registry.value);
    query.finish();
    auto batch = changes();
    auto source = next.source();
    RgnIncrementalRequest request{0, 3, {502, 2}};
    RgnIncrementalUpdateReport updated{};
    require(rgnIncrementalUpdate(query.value, &source, batch.get(), &request, 1000000, &updated)
                == rgnReady,
            "all children adopt grant");
    query.report = updated.current;
    require(query.report.pendingChangedStates == 4, "pending IDs aggregate across children");
    require(query.finish().search.cost == 3 && copy(query).size() == 3,
            "two children repair under one grant");
}
void ownCounters() {
    Graph graph, next;
    next.revision.revision = 2;
    next.edges.erase(next.edges.begin() + 2);
    Factory factory;
    factory.ownWork = true;
    factory.pendingWork = true;
    Registry registry;
    registry.add("host.own-work", factory);
    uint64_t nativeExpansions{};
    {
        Query reference(input(graph, "rgn.lpastar"));
        nativeExpansions = reference.finish().search.statistics.expansions;
    }
    Query query(input(graph, "host.own-work"), registry.value);
    require(query.finish().search.statistics.expansions == nativeExpansions + 1,
            "own pop is counted once in addition to the identical native solver");
    auto batch = changes();
    auto source = next.source();
    RgnIncrementalRequest request{0, 3, {502, 2}};
    RgnIncrementalUpdateReport updated{};
    require(rgnIncrementalUpdate(query.value, &source, batch.get(), &request, 1000000, &updated)
                    == rgnReady
                && updated.current.pendingChangedStates == 4,
            "own and child pending IDs are distinct work");
    query.report = updated.current;
    require(rgnIncrementalAdvance(query.value, 1, &query.report) == rgnPlanning
                && query.report.pendingChangedStates == 3,
            "own dirty step reserves its part of the slice");
    require(query.finish().search.cost == 3 && query.report.pendingChangedStates == 0,
            "own preparation composes with repaired native path");
}
void replacement() {
    Graph graph, next;
    next.revision.revision = 2;
    next.edges.erase(next.edges.begin() + 2);
    Factory factory;
    factory.replaceOnMutation = true;
    Registry registry(2);
    registry.add("host.replace", factory);
    Query query(input(graph, "host.replace"), registry.value);
    query.finish();
    auto batch = changes();
    auto source = next.source();
    RgnIncrementalRequest request{0, 3, {502, 2}};
    RgnIncrementalUpdateReport updated{};
    require(rgnIncrementalUpdate(query.value, &source, batch.get(), &request, 1000000, &updated)
                    == rgnReady
                && updated.status == rgnIncrementalAccepted,
            "explicit release/replacement under the same grant");
    query.report = updated.current;
    require(query.finish().search.cost == 3, "new selected native backend");
    request.initial = 2;
    request.revision.revision = 3;
    require(rgnIncrementalReanchor(query.value, &request, 1000000, &updated) == rgnReady
                && updated.status == rgnIncrementalAccepted,
            "replacement really changed LPA* to D* Lite");
    query.report = updated.current;
    query.finish(rgnSearchNoPath);
}

void contracts() {
    for (int failure = 0; failure < 4; ++failure) {
        Graph graph;
        Factory factory;
        factory.badSnapshot = failure == 0;
        factory.throwCreate = failure == 1;
        factory.throwAdvance = failure == 2;
        if (failure == 3)
            factory.targets = {"host.absent"};
        Registry registry;
        registry.add("host.custom", factory);
        {
            Query query(input(graph, "host.custom"), registry.value);
            query.finish(failure == 0   ? rgnSearchInvalidSource
                         : failure == 3 ? rgnSearchUnsupported
                                        : rgnSearchCallbackFailure);
        }
        require(factory.destroyed == 1, "partial host state retired once");
    }
    Graph graph;
    Factory factory;
    Registry registry;
    registry.add("host.custom", factory);
    auto definition = factory.definition();
    require(rgnIncrementalRegistryAdd(
                registry.value, {"rgn.lpastar", 11}, &definition, &registry.report)
                == rgnInvalid,
            "built-in cannot be replaced");
    Query query(input(graph, "host.custom"), registry.value);
    query.finish();
    factory.rejectBefore = true;
    Graph next;
    next.revision.revision = 2;
    auto source = next.source();
    auto batch = changes();
    RgnIncrementalRequest request{0, 3, {502, 2}};
    RgnIncrementalUpdateReport output{};
    require(rgnIncrementalUpdate(query.value, &source, batch.get(), &request, 10000, &output)
                    == rgnUnsupported
                && output.status == rgnIncrementalRefused && output.current.episode == 1,
            "reversible host preflight refusal");
    require(copy(query).size() == 4, "refusal preserves previous publication");
}
void resources() {
    for (int mode = 0; mode < 7; ++mode) {
        Graph graph;
        Factory factory;
        Registry registry(mode == 0 ? 0 : 8, mode == 1 ? 0 : 4, mode == 2 ? 1 : 128);
        factory.overSlice = mode == 3;
        factory.badSteps = mode == 4;
        registry.add("host.custom", factory);
        auto data = input(graph, "host.custom");
        if (mode == 5)
            data.limits.maximumRetainedBytes = 16;
        if (mode == 6)
            data.limits.maximumScratchBytes = 0;
        Query query(data, registry.value);
        query.finish(mode >= 2 && mode <= 4 ? rgnSearchInvalidSource : rgnSearchMemoryLimit);
    }
    Graph graph;
    Factory factory;
    Registry registry;
    registry.add("host.custom", factory);
    uint64_t exact{};
    {
        Query query(input(graph, "host.custom"), registry.value);
        exact = query.finish().grantWork;
    }
    {
        Query query(input(graph, "host.custom", exact), registry.value);
        query.finish();
    }
    {
        Query query(input(graph, "host.custom", exact - 1), registry.value);
        query.finish(rgnSearchWorkLimit);
    }
    Factory outer, inner;
    outer.late = true;
    outer.targets = {"host.inner"};
    inner.eager = true;
    registry.add("host.outer", outer);
    registry.add("host.inner", inner);
    Query query(input(graph, "host.outer"), registry.value);
    query.finish();
    require(inner.created == 1, "nested eager creation respects shared slice");
}
void ownership() {
    for (int mode = 0; mode < 4; ++mode) {
        Graph graph;
        if (mode == 2)
            graph.edges.clear();
        Factory factory;
        factory.failCancel = mode == 3;
        Registry registry;
        registry.add("host.cancel", factory);
        Query query(input(graph, "host.cancel"), registry.value);
        if (mode == 1 || mode == 2)
            query.finish(mode == 1 ? rgnSearchFound : rgnSearchNoPath);
        const auto before = query.report;
        const auto expected = mode == 3 ? rgnSearchCallbackFailure : rgnSearchCancelled;
        // Cancel's operation status acknowledges entry; callback failures are
        // preserved in the session snapshot, not promoted to a decode failure.
        const auto status = rgnReady;
        require(rgnIncrementalCancel(query.value, &query.report) == status
                    && query.report.search.status == expected && !query.report.search.pathSize
                    && query.report.search.cost == 0 && factory.cancelled == 1
                    && query.report.grantWork == before.grantWork,
                "cancel pending/found/noPath invalidates publication without new grant");
        require(rgnIncrementalCancel(query.value, &query.report) == status
                    && factory.cancelled == 1,
                "cancel callback is not repeated after cancellation/failure");
        std::array<RgnSearchPathStep, 4> output{};
        output[0].state = 77;
        uint64_t count = 999;
        require(
            rgnIncrementalCopyPath(query.value, output.data(), output.size(), &count, &query.report)
                    == rgnAbsent
                && !count && output[0].state == 77,
            "cancel leaves no old path publication");
        RgnIncrementalRequest request{0, 3, {502, 2}};
        RgnIncrementalUpdateReport updated{};
        require(rgnIncrementalRefresh(query.value, &request, 100000, &updated) != rgnReady
                    && updated.status == rgnIncrementalTerminal,
                "cancel/failure cannot be refreshed into a new grant");
    }
    Graph graph;
    Factory factory;
    Registry registry;
    registry.add("host.custom", factory);
    {
        Query query(input(graph, "host.custom"), registry.value);
        uint32_t wrong{};
        std::thread other([&] {
            RgnSearchRegistryReport output{};
            wrong = rgnIncrementalRegistryInspect(registry.value, &output);
        });
        other.join();
        require(wrong == rgnWrongThread, "registry confinement");
        factory.duringAdvance = [&](uint64_t token) {
            RgnIncrementalReport output{};
            require(rgnIncrementalRead(query.value, &output) == rgnReentrant,
                    "query reentry blocked");
            uint64_t steps{};
            require(rgnIncrementalRemainingSteps(token, &steps) == rgnReady, "current token");
        };
        query.finish();
        uint64_t steps{};
        require(rgnIncrementalRemainingSteps(factory.token, &steps) == rgnStale, "expired view");
    }
    for (int mode = 0; mode < 3; ++mode) {
        Graph original, next;
        next.revision.revision = 2;
        Factory contradictory;
        if (mode == 1) {
            contradictory.targets = {"rgn.lpastar", "rgn.dstar"};
            contradictory.omitSecond = true;
        } else if (mode == 2)
            contradictory.throwMutate = true;
        else
            contradictory.rejectAfter = true;
        Registry owned;
        owned.add("host.contradiction", contradictory);
        Query query(input(original, "host.contradiction"), owned.value);
        query.finish();
        auto batch = changes();
        auto source = next.source();
        RgnIncrementalRequest request{0, 3, {502, 2}};
        RgnIncrementalUpdateReport output{};
        require(rgnIncrementalUpdate(query.value, &source, batch.get(), &request, 1000000, &output)
                        == rgnReady
                    && output.status == rgnIncrementalAccepted
                    && output.current.search.status == rgnSearchCallbackFailure
                    && output.current.episode == 2,
                "irreversible contradiction adopts safe terminal episode");
        query.report = output.current;
        auto calls = contradictory.advanced;
        query.finish(rgnSearchCallbackFailure);
        require(contradictory.advanced == calls, "terminal contradiction never retries host");
    }
}
void publication() {
    for (int mode = 0; mode < 3; ++mode) {
        Graph graph;
        Factory factory;
        factory.badCopy = mode == 0;
        factory.copyAdvance = mode == 1;
        factory.copyRelease = mode == 2;
        Registry registry;
        registry.add("host.custom", factory);
        Query query(input(graph, "host.custom"), registry.value);
        query.finish();
        std::array<RgnSearchPathStep, 8> path{};
        path[0].state = 77;
        uint64_t count{};
        require(rgnIncrementalCopyPath(query.value, path.data(), path.size(), &count, &query.report)
                        != rgnReady
                    && query.report.search.status == rgnSearchInvalidSource && path[0].state == 77,
                "atomic copy and copy mutation refusal");
    }
    Graph graph;
    Factory factory;
    factory.failDestroy = true;
    Registry registry;
    registry.add("host.custom", factory);
    {
        Query query(input(graph, "host.custom"), registry.value);
        query.finish();
    }
    require(rgnIncrementalRegistryInspect(registry.value, &registry.report) == rgnReady
                && registry.report.retirementFailures == 1,
            "retirement failure contained without retry");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "category required");
        std::string_view category(argv[1]);
        if (category == "composition") {
            composition();
            ownCounters();
            replacement();
        } else if (category == "contracts")
            contracts();
        else if (category == "resources")
            resources();
        else if (category == "ownership")
            ownership();
        else if (category == "publication")
            publication();
        else
            throw std::runtime_error("unknown category");
        std::cout << "PASS incremental registry " << category << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
