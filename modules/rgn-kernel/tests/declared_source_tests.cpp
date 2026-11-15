// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/declared_movement_source.h>
#include <rgn/movement/sampled_movement.h>
#include <rgn/navigation/navigation.h>
#include "support/tracking_resource.h"
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
constexpr SourceRevision worldRevision{7, 1}, sourceRevision{20, 1};
constexpr MovementBody body{42};
constexpr std::size_t bytes = 1 << 20;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
MovementState state(double x) {
    return {{x, 0, 0}, {1, 0, 0}, MovementSupport{3}, 8};
}
struct Fixture {
    rgn_tests::TrackingResource memory;
    WorkBudget modelWork{1000};
    std::vector<DeclaredMovementNode> nodes{{state(0), 0, 2}, {state(1), 2, 1}, {state(2), 3, 0}};
    std::vector<DeclaredMovementEdge> edges{{{2}, 0}, {{1}, 1}, {{2}, 2}};
    std::vector<DeclaredMovementModel> models;
    Fixture() {
        for (const auto pair : std::array<std::array<int, 2>, 3>{{{0, 2}, {0, 1}, {1, 2}}}) {
            const auto from = state(pair[0]), to = state(pair[1]);
            const SampledMovementStep tick{to, *Aabb::fromCorners(from.position, to.position)};
            const auto made = makeSampledMovement({worldRevision,
                                                   {30 + models.size(), 1},
                                                   body,
                                                   from,
                                                   {&tick, 1},
                                                   MovementContact::endpointSupport,
                                                   models.empty() ? 1.0 : 2.0,
                                                   0},
                                                  4096,
                                                  modelWork,
                                                  memory);
            require(bool(made.model), "sample model created");
            models.push_back({made.model, from, to, 1});
        }
    }
    DeclaredMovementSourceBuild build(WorkBudget& work, std::size_t cap = bytes) {
        return makeDeclaredMovementSource(
            sourceRevision, body, nodes, edges, models, cap, work, memory);
    }
};
struct Sink final : MovementTransitionSink {
    std::vector<MovementTransition> values;
    bool stop{};
    bool offer(const MovementTransition& value) override {
        values.push_back(value);
        return !stop;
    }
};
void composition() {
    Fixture fixture;
    WorkBudget work(100);
    const auto made = fixture.build(work);
    require(made.status == MovementStatus::ready && made.source->revision() == sourceRevision,
            "native source owns its revision");
    WorkContext context{work, fixture.memory};
    Sink sink;
    require(made.source->expand({0}, sink, context) == SearchSourceStatus::ready
                && sink.values.size() == 2,
            "complete ordered expansion");
    for (std::size_t index = 0; index < sink.values.size(); ++index) {
        const auto lookup = made.source->describe({index}, context);
        const auto& value = *lookup.transition;
        require(value.action == sink.values[index].action && value.from == SearchState{0}
                    && value.target == fixture.edges[index].target
                    && value.model == fixture.models[index].model
                    && value.request.initial == state(0)
                    && value.request.terminal == fixture.nodes[value.target.value].state,
                "state/action/model/canonical endpoints preserved");
    }
    sink.values.clear();
    sink.stop = true;
    const auto before = work.used();
    require(made.source->expand({0}, sink, context) == SearchSourceStatus::ready
                && sink.values.size() == 1 && work.used() == before + 1,
            "stop emission without scanning remaining edges");
    require(made.source->presence({0}, context).status == SearchSourceStatus::unsupported,
            "no invented incremental capability");
}
void contracts() {
    for (int fault = 0; fault < 8; ++fault) {
        Fixture fixture;
        WorkBudget work(100);
        if (fault == 0)
            fixture.nodes[1].firstEdge = 0;
        if (fault == 1)
            fixture.nodes[0].edgeCount = 100;
        if (fault == 2)
            fixture.edges[0].target = {100};
        if (fault == 3)
            fixture.edges[0].modelIndex = 100;
        if (fault == 4)
            fixture.nodes[1].state.velocity = {};
        if (fault == 5)
            fixture.models[0].model.reset();
        if (fault == 6)
            fixture.models[0].duration = std::numeric_limits<double>::infinity();
        if (fault == 7)
            fixture.edges.push_back({{0}, 0});
        const auto made = fixture.build(work);
        require(made.status == MovementStatus::invalidInput && !made.source
                    && !made.statistics.residentBytes,
                "invalid topology/model cannot publish source");
    }
    Fixture fixture;
    WorkBudget work(100);
    const auto made = fixture.build(work);
    WorkContext context{work, fixture.memory};
    Sink sink;
    require(made.source->state({100}, context).status == SearchSourceStatus::invalid
                && made.source->describe({100}, context).status == SearchSourceStatus::invalid
                && made.source->expand({100}, sink, context) == SearchSourceStatus::invalid,
            "unknown canonical IDs refused");
}
void ownership() {
    Fixture fixture;
    WorkBudget work(100);
    auto made = fixture.build(work);
    std::weak_ptr<const MovementModel> captured = fixture.models[0].model;
    auto copy = made.source;
    fixture.nodes.clear();
    fixture.edges.clear();
    fixture.models.clear();
    made.source.reset();
    WorkContext context{work, fixture.memory};
    require(!captured.expired() && copy->state({2}, context).state == state(2)
                && copy->describe({0}, context).transition->request.terminal == state(2),
            "topology copy/model share survive caller mutation and source capture");
    copy.reset();
    require(captured.expired(), "last source capture releases the model");
    // The observing weak_ptr still retains its allocator-backed control block.
    captured.reset();
    require(fixture.memory.live == 0, "last observer releases remaining native control storage");
}
void resources() {
    Fixture fixture;
    std::size_t exact;
    {
        WorkBudget work(100);
        const auto made = fixture.build(work);
        require(work.used() == 9, "N+E+M build credits");
        exact = made.statistics.residentBytes;
        require(exact && made.statistics.peakBytes == exact && made.statistics.controlBytes,
                "real retained measurements");
    }
    WorkBudget exactWork(9);
    auto made = fixture.build(exactWork, exact);
    require(made.status == MovementStatus::ready, "exact byte/work cap");
    WorkBudget reducedWork(8), memoryWork(100);
    require(fixture.build(reducedWork, exact).status == MovementStatus::workLimit
                && fixture.build(memoryWork, exact - 1).status == MovementStatus::memoryLimit,
            "one credit/byte less refuses without partial source");
    WorkContext exhausted{exactWork, fixture.memory};
    require(made.source->describe({0}, exhausted).status == SearchSourceStatus::workLimit,
            "query reuses exhausted original grant");
    fixture.memory.refuse = true;
    WorkBudget allocationWork(100);
    const auto failed = fixture.build(allocationWork);
    require(failed.status == MovementStatus::allocationFailure && !failed.source
                && !failed.statistics.residentBytes,
            "upstream failure differs from quota exhaustion");
    fixture.memory.refuse = false;
}
struct World final : MovementWorld {
    bool blocked{};
    SourceRevision revision() const noexcept override {
        return worldRevision;
    }
    Vec3 gravity() const noexcept override {
        return {};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext&) override {
        require(candidate.request().body.value == body.value
                    && trajectory.bounds(0, 1).bounds.has_value(),
                "native path receives whole-body validator");
        const bool collision = blocked && candidate.request().initial.position.x == 0
                               && candidate.request().terminal.position.x == 2;
        return {collision ? MovementStatus::refused : MovementStatus::ready,
                collision ? MovementRefusal::collision : MovementRefusal::none,
                MovementCoverage::wholeMovement,
                worldRevision};
    }
};
void consumers() {
    for (const bool blocked : {false, true}) {
        Fixture fixture;
        WorkBudget work(10000);
        const auto source = fixture.build(work);
        World world;
        world.blocked = blocked;
        SearchRegistry registry;
        const NavigationSettings settings{std::string(searchAlgorithms::dijkstra),
                                          {16, 32, bytes},
                                          {4096, 0, 0},
                                          {4, 4096, 4096},
                                          {0, 0, 0, 1, 4096},
                                          4096};
        const auto config = NavigationConfigurationBuilder()
                                .common(settings, {50, 1})
                                .requestPolicy({})
                                .resolve({51, 1}, 256);
        require(bool(config.configuration), "real configuration");
        auto opened = NavigationBuilder()
                          .body(body, world)
                          .configuration(*config.configuration)
                          .search(registry)
                          .source(source.source, {0}, {2})
                          .build(state(0), state(2), {52, 1}, work, fixture.memory);
        require(bool(opened.plan), "real native plan");
        for (int index = 0; index < 8 && opened.plan->report().phase == NavigationPhase::planning;
             ++index)
            opened.plan->advance(1);
        const auto report = opened.plan->report();
        require(report.phase == NavigationPhase::ready && report.search.cost == (blocked ? 4 : 1)
                    && opened.plan->prepared()->phases().size() == (blocked ? 2 : 1),
                "shared search/physical preparation chooses valid detour");
    }
}
}
int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "composition")
            composition();
        else if (category == "contracts")
            contracts();
        else if (category == "ownership")
            ownership();
        else if (category == "resources")
            resources();
        else if (category == "consumers")
            consumers();
        else
            return 2;
        std::printf("PASS declared source %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "declared source: %s\n", error.what());
        return 1;
    }
}
