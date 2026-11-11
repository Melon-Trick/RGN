// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/incremental_fixture.h"
#include <cstring>
namespace {
using namespace rgn_test::incremental;
struct Table {
    RgnDestinationField* value{};
    RgnDestinationTableReport report{};
    Table() = default;
    Table(const Table&) = delete;
    ~Table() {
        if (value)
            (void)rgnDestinationFieldDestroy(value);
    }
    void close() {
        require(rgnDestinationFieldDestroy(value) == rgnReady, "close table");
        value = nullptr;
    }
    RgnStatus build(const RgnDestinationTableInput& input) {
        require(!value, "no test handle overwrite");
        return rgnDestinationTableBuild(&input, &value, &report);
    }
};
RgnDestinationTableInput input(Graph& graph, uint64_t destination = 3) {
    return {graph.source(), destination, {64, 128, 1 << 20}, 1000000};
}
RgnDestinationLookupReport
lookup(const Table& table, uint64_t state, RgnStatus expected = rgnReady) {
    RgnDestinationLookupReport report{};
    require(rgnDestinationFieldLookup(table.value, state, {501, 1}, 100000, &report) == expected,
            "lookup status");
    return report;
}
void composition() {
    Graph graph;
    graph.edges.push_back({3, 1, 301, 0, 0, 0});
    Table table;
    require(table.build(input(graph)) == rgnReady && table.report.states == 4,
            "complete directed table");
    require(lookup(table, 0).target == 2 && lookup(table, 0).action == 102,
            "original directed next action");
    require(lookup(table, 1).target == 3 && !lookup(table, 3).hasStep,
            "zero-cost root cycle terminates");
    lookup(table, 99, rgnNoPath);
    require(graph.incoming > 0 && graph.outgoing == 0 && table.report.traversal.sourceCalls > 0
                && table.report.traversal.expansions > 0
                && table.report.traversal.work <= table.report.work,
            "reverse traversal and complete counters");
    RgnDestinationTableReport inspected{};
    require(rgnDestinationTableInspect(table.value, &inspected) == rgnReady
                && inspected.graph.identity == 501 && inspected.states == table.report.states
                && inspected.peakBytes == table.report.peakBytes,
            "inspect actual build statistics");
    RgnDestinationStateReport state{};
    RgnSteeringSampleReport preference{};
    require(rgnDestinationFieldState(table.value, 0, 1000, 65536, &state) == rgnUnsupported
                && !state.hasState,
            "abstract ID is not a physical state");
    require(rgnDestinationFieldFollow(table.value, 0, nullptr, nullptr, 1, 1000, 65536, &preference)
                    == rgnUnsupported
                && !preference.hasPreference,
            "no fabricated physical preference");
}
void contracts() {
    for (int mode = 0; mode < 6; ++mode) {
        Graph graph;
        if (mode == 0)
            graph.exhaustion = rgnSearchSourceMissingData;
        if (mode == 1)
            graph.invalidEmit = true;
        if (mode == 2)
            graph.throwing = true;
        if (mode == 3)
            graph.metadataThrow = true;
        if (mode == 4)
            graph.edges[0].cost = -1;
        Table failed;
        auto args = input(graph);
        if (mode == 5)
            args.graph.presence = nullptr;
        auto status = failed.build(args);
        require(status != rgnReady && !failed.value && failed.report.status == status,
                "no incomplete/invalid publication");
        if (mode == 0)
            require(status == rgnMissingData, "incomplete graph is not noPath");
        if (mode == 2 || mode == 3)
            require(status == rgnCallbackFailure, "callback failures stay failures");
    }
    Graph graph;
    Table table;
    require(table.build(input(graph)) == rgnReady, "stale fixture");
    RgnDestinationLookupReport report{};
    require(rgnDestinationFieldLookup(table.value, 0, {501, 2}, 1000, &report) == rgnStale
                && !report.hasStep,
            "explicit table revision");
}
void resources() {
    Graph graph;
    graph.stateCount = 3;
    graph.edges = {{0, 1, 10, 0, 0, 0}, {1, 2, 20, 1, 0, 0}};
    auto args = input(graph, 2);
    Table measured;
    require(measured.build(args) == rgnReady, "measure table resources");
    args.limits = {3, 1, measured.report.peakBytes};
    args.work = measured.report.work;
    Table exact;
    require(exact.build(args) == rgnReady && exact.report.work == measured.report.work,
            "exact table/search combined quota");
    for (unsigned mode = 0; mode < 4; ++mode) {
        auto shortInput = args;
        if (mode == 0)
            --shortInput.limits.maximumStates;
        if (mode == 1)
            --shortInput.limits.maximumQueuedEntries;
        if (mode == 2)
            --shortInput.limits.maximumBytes;
        if (mode == 3)
            --shortInput.work;
        Table failed;
        require(failed.build(shortInput) == (mode == 3 ? rgnWorkLimit : rgnMemoryLimit)
                    && !failed.value,
                "one less quota cannot publish");
    }
    RgnDestinationLookupReport report{};
    require(rgnDestinationFieldLookup(exact.value, 0, {501, 1}, 0, &report) == rgnWorkLimit
                && !report.hasStep,
            "lookup gets an explicit separate grant");
}
void ownership() {
    Graph graph;
    Table retained;
    require(retained.build(input(graph)) == rgnReady, "retained table");
    auto before = retained.report;
    graph.callback = [&] {
        auto sentinel = before;
        const auto bytes = sentinel;
        require(rgnDestinationTableInspect(retained.value, &sentinel) == rgnReentrant
                    && std::memcmp(&sentinel, &bytes, sizeof sentinel) == 0,
                "reentrant report untouched");
        RgnDestinationField* pointer = retained.value;
        require(rgnDestinationFieldShare(retained.value, &pointer) == rgnReentrant
                    && pointer == retained.value,
                "share cannot reset an active caller output");
        require(rgnDestinationFieldDestroy(retained.value) == rgnReentrant,
                "retirement refused during graph callbacks");
        require(rgnDestinationTableBuild(nullptr, &pointer, &sentinel) == rgnReentrant
                    && pointer == retained.value,
                "nested build is not a retry and leaves outputs");
    };
    Table other;
    require(other.build(input(graph)) == rgnReady,
            "independent table under refused peer operations");
    uint64_t remaining{};
    require(rgnSearchRemaining(graph.token, &remaining) == rgnStale,
            "expired graph callback token");
    RgnStatus wrong{};
    std::thread thread([&] {
        RgnDestinationTableReport report{};
        wrong = rgnDestinationTableInspect(retained.value, &report);
    });
    thread.join();
    require(wrong == rgnWrongThread && lookup(retained, 0).hasStep, "wrong thread preserves owner");
}
void publication() {
    Table source, shared;
    {
        auto graph = std::make_unique<Graph>();
        require(source.build(input(*graph)) == rgnReady, "publish standalone table");
        require(rgnDestinationFieldShare(source.value, &shared.value) == rgnReady,
                "constant shared table");
        graph.reset();
    }
    source.close();
    require(lookup(shared, 0).target == 2 && !lookup(shared, 3).hasStep,
            "all graph callbacks gone before shared reads");
    RgnDestinationTableReport stats{};
    require(rgnDestinationTableInspect(shared.value, &stats) == rgnReady && stats.destination == 3
                && stats.states == 4,
            "build statistics survive callback and original-handle retirement");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "category");
        const std::string_view category(argv[1]);
        if (category == "composition")
            composition();
        else if (category == "contracts")
            contracts();
        else if (category == "resources")
            resources();
        else if (category == "ownership")
            ownership();
        else if (category == "publication")
            publication();
        else
            require(false, "unknown category");
        std::cout << "PASS destination table " << category << '\n';
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
