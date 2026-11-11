// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <array>
#include <cstring>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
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
    RgnRevision revision{501, 1};
    std::vector<RgnSearchArc> edges{
        {0, 1, 101, 3, 0, 0}, {0, 2, 102, 1, 0, 0}, {2, 1, 201, 1, 0, 0}, {1, 3, 103, 0, 0, 0}};
    uint64_t token{}, outgoing{}, incoming{};
    uint32_t exhaustion{rgnSearchSourceReady};
    bool workFail{}, memoryFail{}, invalidEmit{}, throwing{}, metadataThrow{};
    std::function<void()> callback;
    RgnRevisableGraph source() {
        return {
            this,
            [](void* user) -> RgnRevision {
                auto& self = *static_cast<Graph*>(user);
                if (self.metadataThrow)
                    throw std::runtime_error("metadata");
                return self.revision;
            },
            [](void* user, uint64_t token, uint64_t state, RgnSearchPresence* result) {
                auto& self = *static_cast<Graph*>(user);
                self.token = token;
                if (self.callback)
                    self.callback();
                if (self.workFail)
                    (void)rgnSearchConsume(token, UINT64_MAX);
                if (self.memoryFail) {
                    void* ignored{};
                    (void)rgnSearchScratchAllocate(token, UINT64_MAX, 8, &ignored);
                }
                *result = {rgnSearchSourceReady, state < 4 ? 1U : 0U};
                return RgnStatus(rgnReady);
            },
            [](void* user, uint64_t token, uint64_t state, uint32_t direction, uint32_t* result) {
                auto& self = *static_cast<Graph*>(user);
                self.token = token;
                if (self.throwing)
                    throw std::runtime_error("arcs");
                if (direction == rgnSearchOutgoing)
                    ++self.outgoing;
                else
                    ++self.incoming;
                for (auto arc : self.edges) {
                    if ((direction == rgnSearchOutgoing ? arc.from : arc.target) != state)
                        continue;
                    if (self.invalidEmit)
                        arc.reserved = 1;
                    if (rgnSearchArcEmit(token, &arc) != rgnReady)
                        break;
                }
                *result = rgnSearchSourceReady;
                return RgnStatus(rgnReady);
            },
            [](void*, uint64_t, uint64_t, uint64_t, RgnSearchBound* result) {
                *result = {rgnSearchSourceReady, 0, 0};
                return RgnStatus(rgnReady);
            },
            [](void* user) { return static_cast<Graph*>(user)->exhaustion; }};
    }
};
RgnIncrementalOpenInput input(Graph& graph, std::string_view key, uint64_t work = 1000000) {
    return {{key.data(), key.size()},
            graph.source(),
            {0, 3, {502, 1}},
            {64, 128, 1 << 20, 65536, 16},
            work,
            128,
            65536};
}
struct Query {
    RgnIncrementalQuery* value{};
    RgnIncrementalReport report{};
    explicit Query(const RgnIncrementalOpenInput& data) {
        require(rgnIncrementalOpen(&data, &value, &report) == rgnReady && value,
                "open native session");
    }
    Query(const Query&) = delete;
    ~Query() {
        if (value)
            (void)rgnIncrementalDestroy(value);
    }
    RgnIncrementalReport finish(uint32_t phase = rgnSearchFound) {
        for (unsigned step = 0; report.search.status == rgnSearchInProgress && step < 512; ++step)
            (void)rgnIncrementalAdvance(value, 1, &report);
        require(report.search.status == phase, "expected native terminal phase");
        return report;
    }
};
using Changes = std::unique_ptr<RgnSearchChanges, decltype(&rgnSearchChangesDestroy)>;
RgnSearchChangesInput changesInput(std::span<const uint64_t> states) {
    return {{501, 1}, {501, 2}, states.data(), states.size(), 16, 128, 65536, 100000};
}
Changes changes() {
    std::array<uint64_t, 3> states{2, 1, 1};
    auto data = changesInput(states);
    RgnSearchChanges* result{};
    RgnSearchChangesReport report{};
    require(rgnSearchChangesCreate(&data, &result, &report) == rgnReady
                && report.changedStates == 2,
            "canonical shared batch deduplicates original input");
    states.fill(99);
    return Changes(result, rgnSearchChangesDestroy);
}
std::vector<RgnSearchPathStep> copy(Query& query) {
    std::vector<RgnSearchPathStep> path(query.report.search.pathSize);
    uint64_t count{};
    require(rgnIncrementalCopyPath(query.value, path.data(), path.size(), &count, &query.report)
                    == rgnReady
                && count == path.size(),
            "whole native path");
    return path;
}
void search() {
    for (auto key : {"rgn.lpastar", "rgn.dstarlite", "rgn.dstar"}) {
        Graph graph, next;
        next.revision.revision = 2;
        next.edges.erase(next.edges.begin() + 2);
        Query query(input(graph, key));
        auto first = query.finish();
        auto path = copy(query);
        require(first.search.cost == 2 && path.size() == 4 && path[1].state == 2
                    && path[2].action == 201 && path.back().cost == 2,
                "directed native optimal path and zero arc");
        auto batch = changes();
        auto snapshot = next.source();
        RgnIncrementalRequest request{0, 3, {502, 2}};
        RgnIncrementalUpdateReport updated{};
        require(
            rgnIncrementalUpdate(query.value, &snapshot, batch.get(), &request, 100000, &updated)
                    == rgnReady
                && updated.status == rgnIncrementalAccepted && updated.current.episode == 2,
            "explicit accepted episode");
        batch.reset();
        query.report = updated.current;
        auto second = query.finish();
        require(
            second.graph.revision == 2 && second.search.cost == 3 && copy(query).size() == 3
                && second.totalWork > first.totalWork && graph.incoming > 0 && graph.outgoing > 0,
            "native repair after deleted arc, both adjacency directions and shared batch lifetime");
        request.initial = 2;
        request.revision.revision = 3;
        auto code = rgnIncrementalReanchor(query.value, &request, 100000, &updated);
        if (std::string_view(key) == "rgn.lpastar") {
            require(code == rgnUnsupported && updated.status == rgnIncrementalRequiresRestart,
                    "LPA* cannot silently move start");
            request.initial = 0;
        } else {
            require(code == rgnReady && updated.status == rgnIncrementalAccepted, "D* reanchor");
            query.report = updated.current;
            query.finish(rgnSearchNoPath);
        }
        request.revision.revision = 4;
        require(rgnIncrementalRefresh(query.value, &request, 100000, &updated) == rgnReady
                    && updated.status == rgnIncrementalAccepted,
                "explicit refresh");
        query.report = updated.current;
        query.finish(request.initial == 0 ? rgnSearchFound : rgnSearchNoPath);
    }
}
void validity() {
    Graph graph, next;
    next.revision.revision = 2;
    auto snapshot = next.source();
    Query query(input(graph, "rgn.lpastar"));
    auto batch = changes();
    RgnIncrementalRequest request{0, 3, {502, 2}};
    RgnIncrementalUpdateReport updated{};
    require(rgnIncrementalUpdate(query.value, &snapshot, batch.get(), &request, 100000, &updated)
                    == rgnRefused
                && updated.status == rgnIncrementalBusy && updated.work == 0,
            "busy update no grant");
    query.finish();
    auto original = query.report;
    request.revision.revision = 1;
    require(rgnIncrementalUpdate(query.value, &snapshot, batch.get(), &request, 100000, &updated)
                    == rgnInvalid
                && updated.current.episode == 1 && updated.current.grantWork == original.grantWork,
            "old request revision leaves current grant and publication");
    request.revision.revision = 2;
    next.metadataThrow = true;
    require(rgnIncrementalUpdate(query.value, &snapshot, batch.get(), &request, 100000, &updated)
                    == rgnCallbackFailure
                && updated.current.search.status == rgnSearchFound,
            "bad candidate metadata preserves old data");
    require(copy(query).size() == 4, "old path still owned, not physical validation of next world");
    for (int mode = 0; mode < 5; ++mode) {
        Graph bad;
        bad.workFail = mode == 0;
        bad.memoryFail = mode == 1;
        bad.invalidEmit = mode == 2;
        bad.throwing = mode == 3;
        if (mode == 4) {
            bad.edges.clear();
            bad.exhaustion = rgnSearchSourceMissingData;
        }
        Query failed(input(bad, "rgn.lpastar"));
        failed.finish(mode == 0   ? rgnSearchWorkLimit
                      : mode == 1 ? rgnSearchMemoryLimit
                      : mode == 2 ? rgnSearchInvalidSource
                      : mode == 3 ? rgnSearchCallbackFailure
                                  : rgnSearchMissingData);
        require(failed.report.search.pathSize == 0, "no path on source failure");
    }
    auto unknown = input(graph, "host.missing");
    RgnIncrementalQuery* missing{};
    RgnIncrementalReport result{};
    require(rgnIncrementalOpen(&unknown, &missing, &result) == rgnUnsupported && !missing,
            "no strategy fallback");
}
void resources() {
    Graph graph, next;
    next.revision.revision = 2;
    uint64_t exact{};
    {
        Query query(input(graph, "rgn.lpastar"));
        exact = query.finish().grantWork;
    }
    {
        Query query(input(graph, "rgn.lpastar", exact));
        query.finish();
    }
    {
        Query query(input(graph, "rgn.lpastar", exact - 1));
        query.finish(rgnSearchWorkLimit);
    }
    std::array<uint64_t, 3> ids{2, 1, 1};
    auto data = changesInput(ids);
    RgnSearchChanges* batch{};
    RgnSearchChangesReport measured{};
    require(rgnSearchChangesCreate(&data, &batch, &measured) == rgnReady, "batch baseline");
    (void)rgnSearchChangesDestroy(batch);
    data.work = measured.work;
    data.maximumBytes = measured.peakBytes;
    require(rgnSearchChangesCreate(&data, &batch, &measured) == rgnReady,
            "exact native batch caps");
    (void)rgnSearchChangesDestroy(batch);
    for (int mode = 0; mode < 4; ++mode) {
        auto limited = data;
        if (mode == 0)
            --limited.work;
        if (mode == 1)
            --limited.maximumBytes;
        if (mode == 2)
            limited.maximumInputBytes = sizeof(uint64_t) * ids.size() - 1;
        if (mode == 3)
            limited.maximumInputStates = ids.size() - 1;
        require(rgnSearchChangesCreate(&limited, &batch, &measured)
                        == (mode == 0   ? rgnWorkLimit
                            : mode == 3 ? rgnRefused
                                        : rgnMemoryLimit)
                    && !batch,
                "one-less change resources never publish");
    }
    Query query(input(graph, "rgn.lpastar"));
    query.finish();
    auto original = query.report;
    auto owned = changes();
    auto snapshot = next.source();
    RgnIncrementalRequest request{0, 3, {502, 2}};
    RgnIncrementalUpdateReport updated{};
    require(rgnIncrementalUpdate(query.value, &snapshot, owned.get(), &request, 0, &updated)
                    == rgnWorkLimit
                && updated.status == rgnIncrementalRefused
                && updated.current.episode == original.episode
                && updated.current.grantWork == original.grantWork,
            "preflight refusal preserves episode grant");
    require(copy(query).size() == 4, "preflight refusal preserves old path");
    uint64_t repairWork{};
    {
        Query measured(input(graph, "rgn.lpastar"));
        measured.finish();
        require(
            rgnIncrementalUpdate(measured.value, &snapshot, owned.get(), &request, 100000, &updated)
                == rgnReady,
            "measure repair episode grant");
        measured.report = updated.current;
        repairWork = measured.finish().grantWork;
    }
    for (uint64_t grant : {repairWork, repairWork - 1}) {
        Query bounded(input(graph, "rgn.lpastar"));
        bounded.finish();
        auto code =
            rgnIncrementalUpdate(bounded.value, &snapshot, owned.get(), &request, grant, &updated);
        require(code == rgnReady && updated.status == rgnIncrementalAccepted,
                "repair preflight fits explicit grant");
        bounded.report = updated.current;
        bounded.finish(grant == repairWork ? rgnSearchFound : rgnSearchWorkLimit);
        require(bounded.report.grantWork <= grant, "repair slices never renew the accepted grant");
    }
    auto low = input(graph, "rgn.lpastar");
    low.maximumOutputBytes = 0;
    Query noOutput(low);
    noOutput.finish();
    std::array<RgnSearchPathStep, 8> buffer{};
    buffer[0].state = 77;
    uint64_t count{};
    require(rgnIncrementalCopyPath(
                noOutput.value, buffer.data(), buffer.size(), &count, &noOutput.report)
                    == rgnMemoryLimit
                && buffer[0].state == 77,
            "output cap prevents all writes");
}
void ownership() {
    Graph graph, next;
    Query query(input(graph, "rgn.lpastar"));
    auto owned = changes();
    uint32_t wrong{};
    std::thread other([&] {
        RgnIncrementalReport output{};
        wrong = rgnIncrementalRead(query.value, &output);
    });
    other.join();
    require(wrong == rgnWrongThread, "session confinement");
    std::thread batchThread([&] {
        RgnSearchChangesReport output{};
        wrong = rgnSearchChangesInspect(owned.get(), &output);
    });
    batchThread.join();
    require(wrong == rgnWrongThread, "batch confinement");
    graph.callback = [&] {
        RgnIncrementalReport output{};
        require(rgnIncrementalRead(query.value, &output) == rgnReentrant,
                "callback reentry blocked");
        uint64_t remaining{};
        require(rgnSearchRemaining(graph.token, &remaining) == rgnReady, "shared work token");
    };
    query.finish();
    uint64_t ignored{};
    require(rgnSearchRemaining(graph.token, &ignored) == rgnStale, "expired token");
    require(rgnSearchArcEmit(graph.token, nullptr) == rgnStale, "expired arc sink");
    RgnSearchChangesReport stats{};
    require(rgnSearchChangesInspect(owned.get(), &stats) == rgnReady && stats.changedStates == 2,
            "immutable batch survives original input");
    next.revision.revision = 2;
    next.edges.erase(next.edges.begin() + 2);
    graph.callback = {};
    Query second(input(graph, "rgn.dstarlite"));
    second.finish();
    auto snapshot = next.source();
    RgnIncrementalRequest request{0, 3, {502, 2}};
    RgnIncrementalUpdateReport updated{};
    require(rgnIncrementalUpdate(query.value, &snapshot, owned.get(), &request, 100000, &updated)
                == rgnReady,
            "first session accepts shared batch");
    query.report = updated.current;
    require(rgnIncrementalUpdate(second.value, &snapshot, owned.get(), &request, 0, &updated)
                    == rgnWorkLimit
                && updated.current.episode == 1 && updated.current.search.status == rgnSearchFound,
            "second session refusal is isolated from first accepted update");
    require(rgnIncrementalUpdate(second.value, &snapshot, owned.get(), &request, 100000, &updated)
                == rgnReady,
            "second session explicitly accepts the same immutable batch");
    second.report = updated.current;
    owned.reset();
    require(query.finish().search.cost == 3 && second.finish().search.cost == 3,
            "both pending sessions retain the shared batch after public owner destruction");
}
void publication() {
    Graph graph;
    Query query(input(graph, "rgn.dstarlite"));
    query.finish();
    std::array<RgnSearchPathStep, 8> output{};
    output[0].state = 77;
    uint64_t count{};
    auto before = query.report.grantWork;
    require(rgnIncrementalCopyPath(query.value, output.data(), 1, &count, &query.report)
                    == rgnRefused
                && count == 4 && output[0].state == 77 && query.report.grantWork == before,
            "small buffer consumes no copy grant and writes nothing");
    ++graph.revision.revision;
    require(rgnIncrementalCopyPath(query.value, output.data(), output.size(), &count, &query.report)
                    == rgnStale
                && output[0].state == 77,
            "stale copy atomic");
    Graph clean;
    Query cancelled(input(clean, "rgn.dstar"));
    require(rgnIncrementalCancel(cancelled.value, &cancelled.report) == rgnReady
                && cancelled.report.search.status == rgnSearchCancelled,
            "explicit cancellation");
    cancelled.finish(rgnSearchCancelled);
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "category required");
        const std::string_view category(argv[1]);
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
            throw std::runtime_error("unknown category");
        std::cout << "PASS incremental query " << category << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
