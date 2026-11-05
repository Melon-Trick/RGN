// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/search_registry.h>
#include <rgn/movement/movement_builder.h>
#include "support/box_world.h"
#include "support/ground_scene.h"
#include "support/tracking_resource.h"
#include <array>
#include <cstdio>
#include <functional>
#include <set>
#include <string_view>

namespace {
using namespace rgn;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
using Host = rgn_tests::GroundSceneHost;
using Fixture = rgn_tests::GroundScene;
SearchReport finish(SearchQuery& query) {
    SearchReport report;
    do {
        report = query.advance(4);
    } while (report.status == SearchStatus::inProgress);
    return report;
}
std::unique_ptr<SearchQuery>
query(SearchSpace& space, SearchState start, WorkBudget& work, std::pmr::memory_resource& memory) {
    SearchRegistry registry;
    auto result = registry.create(
        searchAlgorithms::aStar, space, start, work, {2000, 20000, 1 << 24}, memory);
    require(bool(result.query), "query creation");
    return std::move(result.query);
}
SearchState nearest(std::span<const MovementState> states, Vec3 desired) {
    require(!states.empty(), "nonempty lattice");
    std::size_t best = 0;
    double distance = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < states.size(); ++i)
        if (const auto d = (states[i].position - desired).length(); d < distance) {
            best = i;
            distance = d;
        }
    return {best};
}
struct Collect final : MovementTransitionSink {
    std::vector<MovementTransition> transitions;
    bool offer(const MovementTransition& transition) override {
        transitions.push_back(transition);
        return true;
    }
};
void checkPartialPaths();
void checkPartialValidity();
void checkPartialResources();
void lattice() {
    Fixture f;
    WorkBudget work(1000000);
    f.host.variants = true;
    auto build = f.build(work);
    require(build.status == SearchSourceStatus::ready && build.source, "lattice generated");
    const auto states = build.source->states();
    require(states.size() > f.mesh->polygons().size() * 2, "edge geometry generated");
    require(build.statistics.residentBytes > 0 && build.statistics.choices == 3,
            "shared retained lattice");
    bool separate = false;
    for (std::size_t i = 1; i < states.size(); ++i)
        if (states[i].position == states[i - 1].position
            && states[i].velocity != states[i - 1].velocity)
            separate = true;
    require(separate, "same position distinct velocity states");
    WorkContext context{work, f.memory};
    Collect collected;
    require(build.source->expand({0}, collected, context) == SearchSourceStatus::ready
                && !collected.transitions.empty(),
            "implicit enumeration");
    for (const auto& transition : collected.transitions) {
        auto decoded = build.source->describe(transition.action, context);
        require(decoded.status == SearchSourceStatus::ready && decoded.transition
                    && decoded.transition->request.initial == transition.request.initial
                    && decoded.transition->request.terminal == transition.request.terminal
                    && decoded.transition->model == transition.model,
                "reproducible action");
        require(transition.request.initial == states[transition.from.value]
                    && transition.request.terminal == states[transition.target.value],
                "canonical endpoints");
    }
    require(build.source->describe({std::numeric_limits<std::uint64_t>::max()}, context).status
                == SearchSourceStatus::invalid,
            "unknown action");
    require(build.source->state({states.size()}, context).status == SearchSourceStatus::invalid,
            "unknown state");
    const auto count = states.size();
    build.source.reset();
    f.host.variants = false;
    auto coarser = f.build(work, {1000, 1 << 22}, {2, 1});
    require(coarser.status == SearchSourceStatus::ready
                && coarser.source->states().size() < count / 2,
            "public sample spacing");
    const std::array<MovementState, 2> anchors{
        {{{1.123, 0, .123}, {}, MovementSupport{1}, 0},
         {{1.123, 0, .123}, {1, 0, 0}, MovementSupport{1}, 0}}};
    auto exact = buildGroundMovementSource(*f.mesh,
                                           f.host,
                                           f.choices,
                                           {1},
                                           {.75, 1},
                                           {1000, 1 << 22},
                                           {51, 1},
                                           work,
                                           f.memory,
                                           anchors);
    require(exact.status == SearchSourceStatus::ready && exact.source->states()[0] == anchors[0]
                && exact.source->states()[1] == anchors[1],
            "exact dynamic anchors precede geometry, without merging or snapping");
    auto bounded = buildGroundMovementSource(
        *f.mesh, f.host, f.choices, {1}, {.75, 1}, {1, 1 << 22}, {51, 2}, work, f.memory, anchors);
    require(bounded.status == SearchSourceStatus::stateLimit && !bounded.source,
            "anchors obey the same state cap");
    auto invalid = anchors;
    invalid[0].position.x = std::numeric_limits<double>::quiet_NaN();
    auto bad = buildGroundMovementSource(*f.mesh,
                                         f.host,
                                         f.choices,
                                         {1},
                                         {.75, 1},
                                         {1000, 1 << 22},
                                         {51, 3},
                                         work,
                                         f.memory,
                                         invalid);
    require(bad.status == SearchSourceStatus::invalid && !bad.source,
            "invalid anchor refuses before publication");
}

void composition() {
    checkPartialPaths();
    Fixture f;
    WorkBudget work(30000000);
    auto build = f.build(work);
    require(build.status == SearchSourceStatus::ready, "source creation");
    const auto states = build.source->states();
    const auto start = nearest(states, {1, 0, 0}), goal = nearest(states, {16, 0, 0});
    MovementSearchSpace space(*build.source, f.host, goal, {1 << 20, 1e-7, 1e-7}, {50, 1});
    const auto sharedBytes = f.memory.live;
    auto search = query(space, start, work, f.memory);
    const auto report = finish(*search);
    std::printf(
        "journey source-states=%zu status=%d cost=%.17g path=%zu proposals=%llu accepted=%llu refused=%llu work=%llu peak=%zu\n",
        states.size(),
        int(report.status),
        report.cost,
        report.pathSize,
        static_cast<unsigned long long>(space.statistics().proposed),
        static_cast<unsigned long long>(space.statistics().accepted),
        static_cast<unsigned long long>(space.statistics().refused),
        static_cast<unsigned long long>(work.used()),
        report.statistics.peakBytes);
    require(report.status == SearchStatus::found, "mixed route found");
    std::vector<SearchPathStep> path(report.pathSize);
    require(search->copyPath(path) == SearchCopyStatus::copied, "path copied");
    std::set<std::uint64_t> kinds;
    double cost = 0;
    WorkContext context{work, f.memory};
    for (std::size_t i = 1; i < path.size(); ++i) {
        const auto lookup = space.describe(*path[i].action, context);
        require(lookup.status == SearchSourceStatus::ready && lookup.transition,
                "path action decoded");
        require(lookup.transition->from == path[i - 1].state
                    && lookup.transition->target == path[i].state,
                "path action state identity");
        const auto& t = *lookup.transition;
        const auto candidate =
            prepareMovement(*t.model, t.request, f.host, {1 << 20, 1e-7, 1e-7}, work, f.memory);
        require(candidate.status == MovementStatus::ready, "chosen movement revalidated");
        kinds.insert(t.model->revision().identity);
        cost += candidate.candidate->program().cost;
    }
    require(kinds == std::set<std::uint64_t>{10, 11, 12},
            "walk jump dash selected by geometry and costs");
    require(cost == report.cost, "route objective preserved");
    require(report.revision == SourceRevision{50, 1}, "attempt includes goal/check provenance");
    search.reset();
    require(f.memory.live == sharedBytes, "no retained per-edge candidate cache");
    // Direction changes neither geometry nor capabilities; reverse remains reachable.
    MovementSearchSpace reverse(*build.source, f.host, start, {1 << 20, 1e-7, 1e-7}, {50, 2});
    auto backwards = query(reverse, goal, work, f.memory);
    require(finish(*backwards).status == SearchStatus::found, "reverse route");
    // Editing a gap wider than the public dash range is not solved by hidden fallback.
    auto narrower = f.choices;
    narrower[2].maximumDistance = 3;
    auto changed = buildGroundMovementSource(
        *f.mesh, f.host, narrower, {1}, {.75, 1}, {1000, 1 << 22}, {31, 1}, work, f.memory);
    require(changed.status == SearchSourceStatus::ready, "changed profile source");
    MovementSearchSpace limited(*changed.source,
                                f.host,
                                nearest(changed.source->states(), {16, 0, 0}),
                                {1 << 20, 1e-7, 1e-7},
                                {50, 3});
    auto blocked = query(limited, nearest(changed.source->states(), {1, 0, 0}), work, f.memory);
    require(finish(*blocked).status == SearchStatus::noPath,
            "finite graph exhausted without gap link");
    for (double scale : {.5, 2.}) {
        Fixture varied(scale, {1000, 0, -1000}, true);
        WorkBudget budget(30000000);
        auto generated = varied.build(budget, {1000, 1 << 22}, {.75 * scale, scale});
        require(generated.status == SearchSourceStatus::ready,
                "scaled/reordered Ground generation");
        const auto a = nearest(generated.source->states(), Vec3{1, 0, 0} * scale + varied.origin);
        const auto b = nearest(generated.source->states(), Vec3{16, 0, 0} * scale + varied.origin);
        MovementSearchSpace mapped(
            *generated.source, varied.host, b, {1 << 20, 1e-7, 1e-7}, {51, 1});
        auto run = query(mapped, a, budget, varied.memory);
        const auto outcome = finish(*run);
        std::printf(
            "journey translated scale=%.1f states=%zu cost=%.17g path=%zu work=%llu peak=%zu\n",
            scale,
            generated.source->states().size(),
            outcome.cost,
            outcome.pathSize,
            static_cast<unsigned long long>(budget.used()),
            outcome.statistics.peakBytes);
        require(outcome.status == SearchStatus::found, "scaled/translated/reordered route");
        std::vector<SearchPathStep> output(run->report().pathSize);
        require(run->copyPath(output) == SearchCopyStatus::copied, "varied path");
        std::set<std::uint64_t> models;
        WorkContext ctx{budget, varied.memory};
        for (std::size_t i = 1; i < output.size(); ++i) {
            auto action = mapped.describe(*output[i].action, ctx);
            require(action.status == SearchSourceStatus::ready, "varied decode");
            const auto& t = *action.transition;
            require(
                prepareMovement(
                    *t.model, t.request, varied.host, {1 << 20, 1e-7, 1e-7}, budget, varied.memory)
                        .status
                    == MovementStatus::ready,
                "varied physical validation");
            models.insert(t.model->revision().identity);
        }
        require(models == std::set<std::uint64_t>{10, 11, 12},
                "same movement families after transform");
    }
}
void validity() {
    checkPartialValidity();
    Fixture f;
    WorkBudget work(1000000);
    auto build = f.build(work);
    require(bool(build.source), "valid fixture");
    MovementSearchSpace space(*build.source, f.host, {1}, {1 << 20, 1e-7, 1e-7}, {50, 4});
    ++f.host.physics.version.revision;
    auto search = query(space, {0}, work, f.memory);
    require(finish(*search).status == SearchStatus::stale, "stale adapter");
    MovementSearchSpace already(*build.source, f.host, {1}, {1 << 20, 1e-7, 1e-7}, {50, 5});
    auto late = query(already, {0}, work, f.memory);
    require(finish(*late).status == SearchStatus::stale, "stale source before query");
    f.host.onSample = [&](WorkContext&) { ++f.host.physics.version.revision; };
    auto changing = f.build(work);
    require(changing.status == SearchSourceStatus::stale && !changing.source,
            "sampler revision changed");
    f.host.onSample = {};
    f.host.sampling = SearchSourceStatus::missingData;
    auto missing = f.build(work);
    require(missing.status == SearchSourceStatus::missingData && !missing.source,
            "missing sampling data");
    f.host.sampling = SearchSourceStatus::ready;
    auto invalid = f.build(work, {1000, 1 << 22}, {0, 1});
    require(invalid.status == SearchSourceStatus::invalid && !invalid.source, "invalid spacing");
    invalid = f.build(work, {1000, 1 << 22}, {.75, 0});
    require(invalid.status == SearchSourceStatus::invalid && !invalid.source, "projection limit");
}
void resources() {
    checkPartialResources();
    Fixture f;
    const auto meshBytes = f.memory.live;
    WorkBudget work(1000000);
    auto build = f.build(work);
    require(build.status == SearchSourceStatus::ready, "measured construction");
    const auto measured = build.statistics.work, peak = build.statistics.peakBytes;
    require(f.memory.live == meshBytes + build.statistics.residentBytes && peak <= 1 << 22,
            "retained accounting");
    build.source.reset();
    require(f.memory.live == meshBytes, "source released");
    WorkBudget shortWork(measured - 1);
    auto shortBuild = f.build(shortWork);
    require(shortBuild.status == SearchSourceStatus::workLimit && !shortBuild.source
                && f.memory.live == meshBytes,
            "construction work limit");
    auto empty = f.build(work, {0, 1 << 22});
    require(empty.status == SearchSourceStatus::stateLimit && !empty.source
                && f.memory.live == meshBytes,
            "state cap");
    auto noMemory = f.build(work, {1000, 0});
    require(noMemory.status == SearchSourceStatus::memoryLimit && !noMemory.source
                && f.memory.live == meshBytes,
            "memory cap");
    f.memory.refuse = true;
    auto refused = f.build(work);
    f.memory.refuse = false;
    require(refused.status == SearchSourceStatus::allocationFailure && !refused.source
                && f.memory.live == meshBytes,
            "upstream allocation refusal");
    f.host.ignoreStop = true;
    empty = f.build(work, {0, 1 << 22});
    f.host.ignoreStop = false;
    require(empty.status == SearchSourceStatus::stateLimit && !empty.source,
            "ignored state sink failure");
    f.host.onSample = [](WorkContext& context) {
        std::pmr::vector<int> scratch(&context.memory);
        scratch.resize(16);
        throw std::runtime_error("host error");
    };
    auto exception = f.build(work);
    f.host.onSample = {};
    require(exception.status == SearchSourceStatus::callbackFailure && !exception.source
                && f.memory.live == meshBytes,
            "exception cleanup");
    WorkBudget exact(measured);
    auto exactBuild = f.build(exact);
    require(exactBuild.status == SearchSourceStatus::ready, "exact construction credits");
    require(f.build(exact).status == SearchSourceStatus::workLimit, "work not refunded by release");
}

struct LinearSource final : MovementSource {
    std::array<MovementState, 3> nodes{{{{0, 0, 0}, {}, MovementSupport{1}, 0},
                                        {{0, 0, 0}, {1, 0, 0}, MovementSupport{1}, 0},
                                        {{1, 0, 0}, {}, MovementSupport{1}, 0}}};
    std::shared_ptr<const MovementModel> model =
        MovementBuilder(rgn_tests::demo::dashing({100, 100, 10, 5}, {1, 0, 0}))
            .build({40, 1})
            .model;
    SourceRevision version{41, 1};
    bool connected{true};
    SearchSourceStatus terminal{SearchSourceStatus::ready};
    mutable unsigned exhaustionCalls{};
    std::function<void()> onExhaustion;
    SourceRevision revision() const noexcept override {
        return version;
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        ++exhaustionCalls;
        if (onExhaustion)
            onExhaustion();
        return terminal;
    }
    MovementNodeResult state(SearchState s, WorkContext&) override {
        return s.value < nodes.size()
                   ? MovementNodeResult{SearchSourceStatus::ready, nodes[s.value]}
                   : MovementNodeResult{SearchSourceStatus::invalid, {}};
    }
    SearchSourceStatus
    expand(SearchState s, MovementTransitionSink& sink, WorkContext& context) override {
        if (s.value >= nodes.size())
            return SearchSourceStatus::invalid;
        if (connected && s.value < 2) {
            auto proposal = describe({s.value}, context);
            if (!sink.offer(*proposal.transition))
                return SearchSourceStatus::invalid;
        }
        return SearchSourceStatus::ready;
    }
    MovementLookup describe(SearchAction action, WorkContext&) override {
        if (action.value >= 2)
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready,
                MovementTransition{{action.value},
                                   {action.value + 1},
                                   action,
                                   model,
                                   {nodes[action.value], nodes[action.value + 1], {1}, 1}}};
    }
};
void checkPartialPaths() {
    LinearSource source;
    rgn_tests::BoxWorld world;
    source.connected = false;
    for (bool partial : {false, true}) {
        source.terminal = partial ? SearchSourceStatus::missingData : SearchSourceStatus::ready;
        source.exhaustionCalls = 0;
        WorkBudget work(100000);
        MovementSearchSpace space(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {60, 1});
        auto search = query(space, {0}, work, *std::pmr::new_delete_resource());
        require(finish(*search).status
                        == (partial ? SearchStatus::missingData : SearchStatus::noPath)
                    && source.exhaustionCalls == 1,
                "movement source completeness survives adapter at exhausted graph");
    }
    source.connected = true;
    source.exhaustionCalls = 0;
    WorkBudget work(100000);
    MovementSearchSpace space(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {60, 2});
    auto search = query(space, {0}, work, *std::pmr::new_delete_resource());
    require(finish(*search).status == SearchStatus::found && source.exhaustionCalls == 0,
            "known movement route does not require complete world");
}
void checkPartialValidity() {
    LinearSource source;
    rgn_tests::BoxWorld world;
    source.connected = false;
    const auto expect = [&](SearchStatus wanted) {
        WorkBudget work(100000);
        MovementSearchSpace space(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {60, 3});
        auto search = query(space, {0}, work, *std::pmr::new_delete_resource());
        require(finish(*search).status == wanted,
                "terminal movement metadata remains typed and coherent");
    };
    source.terminal = SearchSourceStatus::unsupported;
    expect(SearchStatus::unsupported);
    source.terminal = static_cast<SearchSourceStatus>(999);
    expect(SearchStatus::invalidSource);
    source.terminal = SearchSourceStatus::ready;
    source.onExhaustion = [&] { ++world.version.revision; };
    expect(SearchStatus::stale);
    source.onExhaustion = [&] { ++source.version.revision; };
    expect(SearchStatus::stale);
    source.onExhaustion = {};
    MovementSearchSpace recursive(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {60, 4});
    source.onExhaustion = [&] { static_cast<void>(recursive.exhaustionStatus()); };
    require(recursive.exhaustionStatus() == SearchSourceStatus::invalid,
            "ignored nested metadata failure remains latched");
    source.onExhaustion = {};
    WorkBudget work(100);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    require(recursive.evaluate({0}, context).status == SearchSourceStatus::invalid,
            "invalid recursive attempt cannot resume enumeration");
    MovementSearchSpace stale(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {60, 5});
    ++world.version.revision;
    require(stale.exhaustionStatus() == SearchSourceStatus::stale,
            "terminal metadata refuses an already obsolete world");
}
void checkPartialResources() {
    LinearSource source;
    rgn_tests::BoxWorld world;
    source.connected = false;
    source.terminal = SearchSourceStatus::missingData;
    rgn_tests::TrackingResource memory;
    WorkBudget baseline(100000);
    MovementSearchSpace space(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {60, 6});
    auto search = query(space, {0}, baseline, memory);
    const auto full = finish(*search);
    require(full.status == SearchStatus::missingData && source.exhaustionCalls == 1,
            "partial movement baseline");
    search.reset();
    require(memory.live == 0, "no retained source metadata workspace");
    source.exhaustionCalls = 0;
    WorkBudget shortWork(full.statistics.work - 1);
    MovementSearchSpace bounded(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {60, 7});
    auto limited = query(bounded, {0}, shortWork, memory);
    require(finish(*limited).status == SearchStatus::workLimit && source.exhaustionCalls == 0,
            "terminal movement check requires the shared A* credit");
    limited.reset();
    source.exhaustionCalls = 0;
    WorkBudget slicedWork(100000);
    MovementSearchSpace sliced(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {60, 8});
    auto part = query(sliced, {0}, slicedWork, memory);
    while (part->advance(1).status == SearchStatus::inProgress) {}
    require(part->report().status == SearchStatus::missingData
                && slicedWork.used() == baseline.used() && source.exhaustionCalls == 1,
            "slices neither duplicate completeness nor renew work");
}
void extensions() {
    LinearSource source;
    rgn_tests::BoxWorld world;
    WorkBudget work(100000);
    MovementSearchSpace space(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {50, 6});
    auto search = query(space, {0}, work, *std::pmr::new_delete_resource());
    require(finish(*search).status == SearchStatus::found && search->report().pathSize == 3,
            "non-Ground source and dynamic states");
    MovementSearchSpace unknown(source, world, {99}, {1 << 20, 1e-8, 1e-8}, {50, 7});
    auto invalid = query(unknown, {0}, work, *std::pmr::new_delete_resource());
    require(finish(*invalid).status == SearchStatus::invalidSource, "unknown goal");
    // Even an obstacle far from the route makes this host request scratch. The
    // preparation quota is distinct from A*'s larger callback byte allowance.
    world.obstacles.push_back(*Aabb::fromCorners({20, 20, 20}, {21, 21, 21}));
    MovementSearchSpace bounded(source, world, {2}, {0, 1e-8, 1e-8}, {50, 8});
    auto limited = query(bounded, {0}, work, *std::pmr::new_delete_resource());
    require(finish(*limited).status == SearchStatus::memoryLimit,
            "nested quota preserved rather than noPath");
    world.hook = [&](const auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
        return MovementBodyCheck{MovementStatus::ready,
                                 MovementRefusal::none,
                                 MovementCoverage::endpoints,
                                 world.version};
    };
    MovementSearchSpace partial(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {50, 9});
    auto incomplete = query(partial, {0}, work, *std::pmr::new_delete_resource());
    require(finish(*incomplete).status == SearchStatus::unsupported,
            "partial body coverage not noPath");
    for (const auto& entry :
         std::array{std::pair{MovementStatus::missingData, SearchStatus::missingData},
                    std::pair{MovementStatus::phaseLimit, SearchStatus::stateLimit}}) {
        world.hook = [&](const auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
            return world.answer(entry.first);
        };
        MovementSearchSpace typed(source, world, {2}, {1 << 20, 1e-8, 1e-8}, {60, 10});
        auto attempt = query(typed, {0}, work, *std::pmr::new_delete_resource());
        require(finish(*attempt).status == entry.second,
                "new movement phase/data limits survive common search adaptation");
    }
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one journey category required");
        const std::string_view category = argv[1];
        if (category == "lattice")
            lattice();
        else if (category == "composition")
            composition();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else if (category == "extensions")
            extensions();
        else
            throw std::runtime_error("unknown category");
        std::printf("journey %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "journey: %s\n", error.what());
        return 1;
    }
}
