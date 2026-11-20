// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/waypoint_cursor.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/planning/incremental_search.h>
#include <rgn/planning/declared_movement_source.h>
#include "../src/navigation/path_preparation.h"
#include "support/ground_scene.h"
#include "support/volume_scene.h"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <limits>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
constexpr std::uint64_t credits = 100000000;
constexpr NavigationOverridePolicy allow{true, true, true, true, true, true};
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
NavigationSettings settings() {
    return {std::string(searchAlgorithms::aStar),
            {10000, 20000, 4 << 20},
            {1 << 20, 1e-7, 1e-7},
            {256, 4 << 20, 1 << 20},
            {1e-6, 1e-6, 1e-6, .125, 1 << 16},
            1 << 20};
}
NavigationConfiguration resolved(const NavigationSettings& value) {
    auto built = NavigationConfigurationBuilder()
                     .common(value, {40, 1})
                     .requestPolicy(allow)
                     .resolve({41, 1}, 256);
    require(built.configuration.has_value(), "configuration resolved");
    return std::move(*built.configuration);
}
void configuration() {
    auto common = settings();
    NavigationOverrides profile, request;
    profile.search = SearchLimits{12, 24, 4096};
    profile.execution = MovementExecutionSettings{.1, .2, .3, .25, 8192};
    request.search = SearchLimits{4, 8, 2048};
    request.maximumPathBytes = 0;
    auto builder = NavigationConfigurationBuilder()
                       .common(common, {1, 1})
                       .profile(profile, {2, 1})
                       .request(request, {3, 1})
                       .requestPolicy(allow);
    auto result = builder.resolve({4, 1}, 256);
    require(result.status == ConfigurationStatus::ready && result.configuration,
            "all layers resolve");
    const auto& c = *result.configuration;
    require(c.values().search.maximumStates == 4 && c.values().maximumPathBytes == 0,
            "order and explicit zero");
    require(c.origins().search == ConfigurationOrigin::request
                && c.origins().execution == ConfigurationOrigin::profile
                && c.origins().checks == ConfigurationOrigin::common,
            "section provenance");
    require(c.provenance().common == SourceRevision{1, 1}
                && c.provenance().profile == SourceRevision{2, 1}
                && c.provenance().request == SourceRevision{3, 1},
            "all source revisions");
    common.strategy = "changed";
    profile.execution->maximumStep = 9;
    request.search = SearchLimits{99, 99, 99};
    require(c.values().strategy == searchAlgorithms::aStar
                && c.values().execution.maximumStep == .25 && c.values().search.maximumStates == 4,
            "owned frozen values");
    require(NavigationConfigurationBuilder().resolve({0, 0}, 256).status
                == ConfigurationStatus::invalidSettings,
            "required common/policy");
    common = settings();
    NavigationOverrides equal;
    equal.maximumPathBytes = common.maximumPathBytes;
    require(NavigationConfigurationBuilder()
                    .common(common, {1, 1})
                    .request(equal, {2, 1})
                    .requestPolicy({})
                    .resolve({3, 1}, 256)
                    .status
                == ConfigurationStatus::forbiddenOverride,
            "forbidden even equal");
    require(NavigationConfigurationBuilder()
                    .common(common, {1, 1})
                    .requestPolicy(allow)
                    .resolve({2, 1}, 0)
                    .status
                == ConfigurationStatus::keyLimit,
            "explicit key bound");
    common.execution.maximumStep = 0;
    require(builder.resolve({4, 2}, 256).status == ConfigurationStatus::invalidSettings,
            "invalid common not masked by valid later layer");
}
struct Line final : MovementSource {
    SourceRevision version{10, 1};
    std::vector<MovementState> states{
        {{0, 0, 0}, {}, {}, 0}, {{2, 0, 0}, {}, {}, 0}, {{4, 0, 0}, {}, {}, 0}};
    std::vector<std::shared_ptr<const MovementModel>> edgeModels;
    std::shared_ptr<const MovementModel> model =
        MovementBuilder(demo::dashing({20, 40, 20, 10}, {1, 0, 0})).build({11, 1}).model;
    std::function<void(WorkContext&)> callback, stateCallback;
    SearchSourceStatus coverage{SearchSourceStatus::ready};
    std::optional<SearchState> unavailableExpansion, unavailableState;
    SourceRevision revision() const noexcept override {
        return version;
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        return coverage;
    }
    MovementNodeResult state(SearchState id, WorkContext& c) override {
        if (stateCallback)
            stateCallback(c);
        if (!c.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (unavailableState == id)
            return {SearchSourceStatus::missingData, {}};
        return id.value < states.size()
                   ? MovementNodeResult{SearchSourceStatus::ready, states[id.value]}
                   : MovementNodeResult{SearchSourceStatus::invalid, {}};
    }
    MovementLookup describe(SearchAction id, WorkContext& c) override {
        if (!c.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= states.size() - 1)
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready,
                MovementTransition{{id.value},
                                   {id.value + 1},
                                   id,
                                   edgeModels.empty() ? model : edgeModels[id.value],
                                   {states[id.value], states[id.value + 1], {1}, 2}}};
    }
    SearchSourceStatus
    expand(SearchState id, MovementTransitionSink& sink, WorkContext& c) override {
        if (callback)
            callback(c);
        if (id.value >= states.size() - 1)
            return SearchSourceStatus::ready;
        auto edge = describe({id.value}, c);
        if (edge.status != SearchSourceStatus::ready)
            return edge.status;
        if (!sink.offer(*edge.transition))
            return SearchSourceStatus::invalid;
        return unavailableExpansion == id ? SearchSourceStatus::missingData
                                          : SearchSourceStatus::ready;
    }
    SearchPresence presence(SearchState id, WorkContext&) override {
        return {SearchSourceStatus::ready, id.value < states.size()};
    }
    SearchSourceStatus
    incoming(SearchState id, MovementTransitionSink& sink, WorkContext& c) override {
        if (id.value == 0)
            return SearchSourceStatus::ready;
        auto edge = describe({id.value - 1}, c);
        if (edge.status != SearchSourceStatus::ready)
            return edge.status;
        return sink.offer(*edge.transition) ? SearchSourceStatus::ready
                                            : SearchSourceStatus::invalid;
    }
};
struct Fixture {
    rgn_tests::TrackingResource memory;
    rgn_tests::BoxWorld world;
    Line line;
    SearchRegistry registry;
    NavigationConfiguration config = resolved(settings());
    NavigationBuilder builder() {
        return NavigationBuilder()
            .body({1}, world)
            .configuration(config)
            .search(registry)
            .source(line, {0}, {2});
    }
    NavigationBuild build(WorkBudget& work) {
        return builder().open(
            agent({1}).from(line.states.front()).goal(line.states.back()), {12, 1}, work, memory);
    }
};
struct Corrupt final : SearchQuery {
    std::unique_ptr<SearchQuery> inner;
    unsigned mode;
    Corrupt(std::unique_ptr<SearchQuery> inner, unsigned mode)
        : inner(std::move(inner)), mode(mode) {}
    SearchReport changed(SearchReport report) const {
        if (mode == 0)
            ++report.revision.revision;
        if (mode == 2)
            report.cost += 1;
        return report;
    }
    SearchReport advance(std::uint64_t n) override {
        return changed(inner->advance(n));
    }
    SearchReport report() const noexcept override {
        return changed(inner->report());
    }
    void cancel() noexcept override {
        inner->cancel();
    }
    SearchCopyStatus copyPath(std::span<SearchPathStep> output) noexcept override {
        const auto copied = inner->copyPath(output);
        if (copied == SearchCopyStatus::copied) {
            if (mode == 1)
                output.front().state = {99};
            if (mode == 3 && output.size() > 2)
                output[1].cost += 1;
        }
        return copied;
    }
};
void ready(NavigationPlan& plan) {
    for (unsigned i = 0; i < 10000 && plan.report().phase == NavigationPhase::planning; ++i)
        plan.advance(64);
    if (plan.report().phase != NavigationPhase::ready)
        std::fprintf(stderr,
                     "navigation failed issue=%d source=%d search=%d movement=%d refusal=%d\n",
                     int(plan.report().problem.issue),
                     int(plan.report().problem.source),
                     int(plan.report().search.status),
                     int(plan.report().problem.movement),
                     int(plan.report().problem.refusal));
    require(plan.report().phase == NavigationPhase::ready, "whole path prepared");
}
void incrementalConfigurationResolution() {
    auto common = settings();
    NavigationOverrides profile, request;
    const auto resolve = [&] {
        return NavigationConfigurationBuilder()
            .common(common, {1, 1})
            .profile(profile, {2, 1})
            .request(request, {3, 1})
            .requestPolicy({true, true, true, true, true, true, true})
            .resolve({4, 1}, 256);
    };
    auto absent = resolve();
    require(absent.configuration && !absent.configuration->values().incremental
                && !absent.configuration->origins().incremental,
            "static configuration has no invented incremental values or origin");
    common.incremental = NavigationIncrementalResources{4096, 12};
    auto shared = resolve();
    require(shared.configuration
                && shared.configuration->values().incremental->maximumScratchBytes == 4096
                && shared.configuration->values().incremental->maximumChangedStates == 12
                && shared.configuration->origins().incremental == ConfigurationOrigin::common,
            "common incremental section inherited");
    profile.incremental = NavigationIncrementalResources{0, 5};
    auto profiled = resolve();
    require(profiled.configuration
                && profiled.configuration->values().incremental->maximumScratchBytes == 0
                && profiled.configuration->values().incremental->maximumChangedStates == 5
                && profiled.configuration->origins().incremental == ConfigurationOrigin::profile,
            "profile replaces complete section, including zero");
    request.incremental = NavigationIncrementalResources{7, 0};
    auto requested = resolve();
    require(requested.configuration
                && requested.configuration->values().incremental->maximumScratchBytes == 7
                && requested.configuration->values().incremental->maximumChangedStates == 0
                && requested.configuration->origins().incremental == ConfigurationOrigin::request,
            "request replaces whole section without nested inheritance");
    require(requested.configuration->values().search.maximumStates == common.search.maximumStates
                && requested.configuration->values().search.maximumQueuedEntries
                       == common.search.maximumQueuedEntries
                && requested.configuration->values().search.maximumBytes
                       == common.search.maximumBytes,
            "additional resources do not duplicate/override search caps");
    common.incremental.reset();
    profile.incremental.reset();
    auto introduced = resolve();
    require(introduced.configuration
                && introduced.configuration->origins().incremental == ConfigurationOrigin::request,
            "authorized request can supply otherwise missing section");
    request.incremental = NavigationIncrementalResources{std::numeric_limits<std::size_t>::max(),
                                                         std::numeric_limits<std::size_t>::max()};
    auto largest = resolve();
    require(largest.configuration
                && largest.configuration->values().incremental->maximumScratchBytes
                       == std::numeric_limits<std::size_t>::max()
                && largest.configuration->values().incremental->maximumChangedStates
                       == std::numeric_limits<std::size_t>::max(),
            "resolution does not add quotas, allocate their sizes or narrow size_t");
}
void incrementalConfigurationPermissions() {
    auto common = settings();
    common.incremental = NavigationIncrementalResources{4096, 12};
    NavigationOverrides patch;
    patch.incremental = common.incremental;
    for (const auto value :
         {NavigationIncrementalResources{4096, 12}, NavigationIncrementalResources{0, 0}}) {
        patch.incremental = value;
        auto forbidden = NavigationConfigurationBuilder()
                             .common(common, {1, 1})
                             .request(patch, {3, 1})
                             .requestPolicy(allow)
                             .resolve({4, 1}, 256);
        require(
            forbidden.status == ConfigurationStatus::forbiddenOverride && !forbidden.configuration,
            "old six permissions do not silently authorize incremental override, even equal or zero");
        auto permitted = NavigationConfigurationBuilder()
                             .common(common, {1, 1})
                             .request(patch, {3, 1})
                             .requestPolicy({false, false, false, false, false, false, true})
                             .resolve({4, 1}, 256);
        require(permitted.configuration
                    && permitted.configuration->origins().incremental
                           == ConfigurationOrigin::request,
                "incremental permission is independent of search and other permissions");
    }
    auto base = NavigationConfigurationBuilder()
                    .common(common, {1, 1})
                    .requestPolicy({false, false, false, false, false, false, true})
                    .resolve({4, 1}, 256);
    require(bool(base.configuration), "base profile with incremental permission");
    auto restricted = NavigationConfigurationBuilder()
                          .base(*base.configuration)
                          .requestPolicy({})
                          .resolve({4, 2}, 256);
    require(restricted.configuration && !restricted.configuration->requestPolicy().incremental
                && restricted.configuration->values().incremental->maximumChangedStates == 12,
            "restriction does not delete profile values");
    auto escalated = NavigationConfigurationBuilder()
                         .base(*restricted.configuration)
                         .requestPolicy({false, false, false, false, false, false, true})
                         .resolve({4, 3}, 256);
    require(escalated.status == ConfigurationStatus::forbiddenOverride && !escalated.configuration,
            "base cannot escalate incremental permission");
    auto refused = NavigationConfigurationBuilder()
                       .base(*restricted.configuration)
                       .request(patch, {3, 1})
                       .resolve({4, 3}, 256);
    require(refused.status == ConfigurationStatus::forbiddenOverride && !refused.configuration,
            "restricted base rejects incremental patch");
    auto mixed = patch;
    mixed.maximumPathBytes = 0;
    auto atomic = NavigationConfigurationBuilder()
                      .base(*base.configuration)
                      .request(mixed, {3, 1})
                      .resolve({4, 3}, 256);
    require(atomic.status == ConfigurationStatus::forbiddenOverride && !atomic.configuration
                && base.configuration->values().maximumPathBytes == common.maximumPathBytes,
            "one forbidden section rejects whole immutable request");
}
void incrementalConfigurationSnapshot() {
    auto base = []() {
        auto common = settings();
        NavigationOverrides profile;
        profile.incremental = NavigationIncrementalResources{256, 3};
        auto built = NavigationConfigurationBuilder()
                         .common(common, {1, 1})
                         .profile(profile, {2, 1})
                         .requestPolicy({true, true, true, true, true, true, true})
                         .resolve({4, 1}, 256);
        require(bool(built.configuration), "profile owns values after local setup dies");
        return std::move(*built.configuration);
    }();
    NavigationOverrides patch;
    patch.incremental = NavigationIncrementalResources{512, 7};
    auto query =
        NavigationConfigurationBuilder().base(base).request(patch, {3, 1}).resolve({4, 2}, 256);
    auto inherited = NavigationConfigurationBuilder().base(base).resolve({4, 3}, 256);
    patch.incremental->maximumScratchBytes = 999;
    require(query.configuration && inherited.configuration
                && query.configuration->values().incremental->maximumScratchBytes == 512
                && inherited.configuration->values().incremental->maximumScratchBytes == 256
                && inherited.configuration->origins().incremental == ConfigurationOrigin::profile,
            "request/parallel inheritance preserve independent snapshots");
    require(query.configuration->provenance().common == SourceRevision{1, 1}
                && query.configuration->provenance().profile == SourceRevision{2, 1}
                && query.configuration->provenance().request == SourceRevision{3, 1},
            "new section uses same revision provenance");
    require(NavigationConfigurationBuilder().base(*query.configuration).resolve({4, 4}, 256).status
                == ConfigurationStatus::invalidSettings,
            "request-derived config cannot become a permission base");
    // Static navigation must not consume unrelated incremental quotas, even zero.
    Fixture f;
    auto staticValues = settings();
    staticValues.incremental = NavigationIncrementalResources{0, 0};
    f.config = resolved(staticValues);
    WorkBudget work(credits);
    auto plan = f.build(work);
    require(bool(plan.plan), "static builder accepts explicit incremental section");
    f.config = resolved(settings());
    ready(*plan.plan);
    auto sequence = plan.plan->takeSequence();
    require(sequence && sequence->cost() == 4
                && plan.plan->configuration().values().incremental->maximumScratchBytes == 0
                && !f.config.values().incremental,
            "live plan owns original config; static path does not use incremental zero caps");
}
void selection() {
    for (bool sourceFirst : {false, true})
        for (bool populated : {false, true}) {
            Fixture invalid;
            WorkBudget budget(credits);
            unsigned calls{};
            invalid.line.stateCallback = [&](auto&) { ++calls; };
            const std::array<double, 1> durations{2};
            const auto other =
                MovementBuilder(demo::dashing({20, 40, 20, 10}, {9, 0, 0})).build({88, 1}).model;
            const std::array<MovementChoice, 1> supplied{{{other, 20, durations}}};
            const auto choices = populated ? std::span<const MovementChoice>(supplied)
                                           : std::span<const MovementChoice>{};
            NavigationBuilder mixed;
            mixed.body({1}, invalid.world).configuration(invalid.config).search(invalid.registry);
            if (sourceFirst)
                mixed.source(invalid.line, {0}, {2}).movements(choices);
            else
                mixed.movements(choices).source(invalid.line, {0}, {2});
            const auto built = mixed.build(invalid.line.states.front(),
                                           invalid.line.states.back(),
                                           {89, 1},
                                           budget,
                                           invalid.memory);
            require(
                !built.plan && built.problem.issue == NavigationIssue::invalidSettings,
                "advanced source cannot silently ignore explicit empty/foreign movement choices");
            require(
                calls == 0 && budget.used() == 0 && invalid.memory.allocations == 0,
                "ambiguous inputs rejected before source callbacks, credits or payload allocations");
        }
    Fixture f;
    WorkBudget work(credits);
    auto values = settings();
    values.strategy = "host.missing";
    f.config = resolved(values);
    auto unknown = f.build(work);
    require(!unknown.plan && unknown.problem.issue == NavigationIssue::strategy
                && unknown.problem.strategy == SearchCreationStatus::unknownStrategy,
            "no strategy fallback");
    values.strategy = "host.empty";
    f.config = resolved(values);
    require(f.registry.add(
                "host.empty",
                [](auto&, auto, auto&, auto, auto&) -> std::unique_ptr<SearchQuery> { return {}; }),
            "custom factory");
    require(f.build(work).problem.strategy == SearchCreationStatus::invalidFactory,
            "invalid extension not success");
    f.config = resolved(settings());
    auto built = f.build(work);
    require(bool(built.plan), "common source composition");
    ready(*built.plan);
    auto sequence = built.plan->takeSequence();
    require(sequence && sequence->phases().size() == 2 && sequence->cost() == 4,
            "real registry search and prepared transitions");
    require(sequence->phases()[0].candidate.request().terminal
                == sequence->phases()[1].candidate.request().initial,
            "full canonical junction");
    require(!built.plan->takeSequence() && !built.plan->execution({20, 1}),
            "one owned output transfer");
    built.plan.reset();
    require(sequence->phases()[0].model == f.line.model,
            "result survives plan, shared profile model retained");
    values = settings();
    values.strategy = searchAlgorithms::dijkstra;
    f.config = resolved(values);
    auto dijkstra = f.build(work);
    require(bool(dijkstra.plan), "resolved Dijkstra selection reaches registry");
    ready(*dijkstra.plan);
    auto selected = dijkstra.plan->takeSequence();
    require(selected && selected->cost() == sequence->cost() && selected->phases().size() == 2,
            "Dijkstra prepares the same valid source cost without fallback");
    for (unsigned mode = 0; mode < 4; ++mode) {
        Fixture invalid;
        auto values = settings();
        values.strategy = "host.corrupt";
        invalid.config = resolved(values);
        require(
            invalid.registry.add(
                "host.corrupt",
                [&invalid, mode](auto& source, auto start, auto& work, auto limits, auto& memory)
                    -> std::unique_ptr<SearchQuery> {
                    auto native = invalid.registry.create(
                        searchAlgorithms::aStar, source, start, work, limits, memory);
                    return std::make_unique<Corrupt>(std::move(native.query), mode);
                }),
            "extension fixture registration");
        WorkBudget budget(credits);
        auto built = invalid.build(budget);
        require(bool(built.plan), "factory constructed");
        for (unsigned i = 0; i < 100 && built.plan->report().phase == NavigationPhase::planning;
             ++i)
            built.plan->advance(64);
        require(
            built.plan->report().phase == NavigationPhase::failed && !built.plan->takeSequence(),
            "wrong revision/root/final or intermediate cost never becomes an executable result");
    }
}
// Test-only three-state topology. Stable IDs/actions are defined explicitly;
// incoming enumeration reuses ORIGINAL physical proposals, never reversed
// movement. This fixture is not a production Ground/Volume revision adapter.
struct PhysicalLineGraph final : RevisableSearchGraph {
    SourceRevision version;
    mutable Line source;
    mutable rgn_tests::BoxWorld world;
    mutable std::optional<MovementSearchSpace> space;
    PhysicalLineGraph(std::uint64_t epoch, const Line& base, bool blocked)
        : version{80, epoch}, source(base) {
        source.version = {10, epoch};
        world.version = {7, epoch};
        if (blocked)
            world.obstacles.push_back(*Aabb::fromCorners({.8, -1, -1}, {1.2, 1, 1}));
        space.emplace(source, world, SearchState{2}, settings().checks, SourceRevision{81, epoch});
    }
    SourceRevision revision() const noexcept override {
        return version;
    }
    SearchPresence presence(SearchState state, WorkContext& context) const override {
        if (state.value >= source.states.size())
            return {SearchSourceStatus::ready, false};
        const auto result = source.state(state, context);
        return {result.status, bool(result.state)};
    }
    SearchBound estimate(SearchState, SearchState, WorkContext&) const override {
        return {SearchSourceStatus::ready, 0};
    }
    SearchSourceStatus arcs(SearchState state,
                            SearchAdjacency direction,
                            SearchArcSink& sink,
                            WorkContext& context) const override {
        if (direction == SearchAdjacency::incoming && state.value == 0)
            return SearchSourceStatus::ready;
        const auto from =
            direction == SearchAdjacency::outgoing ? state : SearchState{state.value - 1};
        struct Forward final : SearchTransitionSink {
            SearchState from;
            SearchArcSink& sink;
            Forward(SearchState f, SearchArcSink& s) : from(f), sink(s) {}
            bool offer(const SearchTransition& edge) override {
                return sink.offer({from, edge.target, edge.action, edge.cost, edge.priority});
            }
        } forward{from, sink};
        return space->expand(from, forward, context);
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        return space->exhaustionStatus();
    }
};
void repairedPreparation() {
    for (const auto tiny : {std::ldexp(1., -53), std::numeric_limits<double>::denorm_min()}) {
        auto source = std::make_shared<Line>();
        source->states.push_back({{6, 0, 0}, {}, {}, 0});
        const std::array costs{1., tiny, tiny};
        for (std::size_t i = 0; i < costs.size(); ++i)
            source->edgeModels.push_back(
                MovementBuilder(demo::dashing({20, 40, 20, 10}, {0, costs[i], 0}))
                    .build({111, i + 1})
                    .model);
        rgn_tests::TrackingResource memory;
        WorkBudget work(credits);
        auto current = std::make_shared<rgn_tests::BoxWorld>();
        auto snapshot = std::make_shared<rgn_tests::BoxWorld>();
        const auto expected =
            tiny == std::numeric_limits<double>::denorm_min() ? 1. : std::nextafter(1., 2.);
        SearchRegistry ordinary;
        for (auto strategy : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
            auto values = settings();
            values.strategy = strategy;
            auto config = resolved(values);
            auto built =
                NavigationBuilder()
                    .body({1}, *current)
                    .configuration(config)
                    .search(ordinary)
                    .source(*source, {0}, {3})
                    .build(source->states.front(), source->states.back(), {112, 1}, work, memory);
            require(bool(built.plan), "fractional static path composed");
            ready(*built.plan);
            auto sequence = built.plan->takeSequence();
            require(sequence && sequence->cost() == expected && sequence->phases().size() == 3,
                    "static path and physical phases share exact additive objective");
        }
        auto values = settings();
        values.strategy = searchAlgorithms::lpaStar;
        values.incremental = NavigationIncrementalResources{1 << 20, 64};
        auto config = resolved(values);
        IncrementalSearchRegistry registry;
        auto built = NavigationBuilder()
                         .body({1}, current)
                         .planning(snapshot)
                         .configuration(config)
                         .search(registry)
                         .source(source, {0}, {3})
                         .buildSession(source->states.front(),
                                       source->states.back(),
                                       {{10, 1}, {113, 1}, {114, 1}},
                                       work,
                                       memory);
        require(bool(built.session), "fractional incremental path composed");
        for (unsigned slice = 0;
             slice < 100 && built.session->report().phase == NavigationSessionPhase::planning;
             ++slice)
            built.session->advance(16);
        require(built.session->prepared() && built.session->prepared()->cost() == expected
                    && built.session->prepared()->phases().size() == 3,
                "LPA* and common physical prefix preparation agree through compact/wide sums");
    }
    rgn_tests::TrackingResource memory;
    Line base;
    IncrementalSearchRegistry registry;
    auto graph = std::make_shared<PhysicalLineGraph>(1, base, false);
    auto work = std::make_unique<WorkBudget>(credits);
    auto made = registry.create(searchAlgorithms::lpaStar,
                                graph,
                                {{0}, {2}, {81, 1}},
                                {64, 64, 1 << 20, 1 << 20, 3},
                                *work,
                                memory);
    require(bool(made.session), "physical fixture LPA* session");
    const auto finish = [&] {
        for (unsigned i = 0; i < 1000; ++i) {
            const auto report = made.session->advance(1);
            if (report.search.status != SearchStatus::inProgress)
                return report;
        }
        throw std::runtime_error("physical repair did not finish");
    };
    const auto prepare = [&](const auto& view, const SearchReport& search) {
        std::vector<SearchPathStep> path(search.pathSize);
        require(made.session->copyPath(path) == SearchCopyStatus::copied,
                "repaired whole path copied");
        return navigation_detail::preparePath(
            path,
            navigation_detail::completePath(search),
            {0},
            {2},
            *view->space,
            view->world,
            MovementSequenceRequest{base.states.front(), base.states.back(), {1}},
            search.revision,
            settings(),
            *work,
            memory,
            [&] {
                navigation_detail::require(!work->exhausted(), NavigationIssue::workLimit);
                navigation_detail::require(view->revision() == made.session->report().graph,
                                           NavigationIssue::stale);
            });
    };
    const auto initial = finish();
    require(initial.search.status == SearchStatus::found, "initial physically valid graph");
    auto prepared = prepare(graph, initial.search);
    require(prepared.sequence && prepared.sequence->phases().size() == 2
                && prepared.sequence->cost() == 4,
            "same physical assembler prepares LPA* actions");
    const auto update = [&](bool blocked) {
        auto next = std::make_shared<PhysicalLineGraph>(graph->version.revision + 1, base, blocked);
        WorkBudget producer(1000);
        const std::array<SearchState, 3> dirty{{{0}, {1}, {2}}};
        auto batch = SearchChangeSetBuilder().states(dirty).build(
            graph->version, next->version, {3, 4096}, producer, memory);
        auto nextWork = std::make_unique<WorkBudget>(credits);
        require(batch.changes
                    && made.session
                           ->update(next,
                                    *batch.changes,
                                    {{0}, {2}, {81, next->version.revision}},
                                    *nextWork)
                           .accepted(),
                "explicit complete physical fixture update");
        work = std::move(nextWork);
        graph = next;
        return finish();
    };
    require(update(true).search.status == SearchStatus::noPath,
            "collision removes a forward physical edge, including incoming view");
    const auto rejectedWorld = graph; // Borrowed world outlives its authority.
    WorkBudget authority(credits);
    MovementExecution obsolete(std::move(prepared.sequence),
                               rejectedWorld->world,
                               nullptr,
                               settings().execution,
                               settings().checks,
                               {82, 1},
                               authority,
                               memory);
    const auto refused =
        obsolete.propose({{1}, graph->world.revision(), 1, 0, base.states.front(), {}}, .125);
    require(!refused.command && refused.update.report.problem.movement == MovementStatus::stale,
            "old prepared route cannot be admitted in revised world");
    const auto repaired = update(false);
    require(repaired.search.status == SearchStatus::found && repaired.episode == 3,
            "same session repairs reconnected physical edge");
    auto current = prepare(graph, repaired.search);
    require(current.sequence && current.sequence->sourceRevision() == graph->world.revision(),
            "repaired result physically revalidated in new world");
    MovementExecution executable(std::move(current.sequence),
                                 graph->world,
                                 nullptr,
                                 settings().execution,
                                 settings().checks,
                                 {82, 2},
                                 authority,
                                 memory);
    const auto admitted =
        executable.propose({{1}, graph->world.revision(), 1, 0, base.states.front(), {}}, .125);
    require(admitted.command && admitted.command->kind() == MovementCommandKind::begin,
            "existing authority admits revalidated repaired proposal");
    // Proposal only: no host application or physical stop is inferred here.
}
struct Counts {
    std::uint64_t navigation, physics, steps;
};
Counts apply(NavigationPlan& plan,
             ForceHost& host,
             WorkBudget& work,
             std::pmr::memory_resource& memory,
             std::optional<double> stopAt = {},
             std::function<void()> edit = {},
             bool maintain = false) {
    ready(plan);
    auto execution = plan.execution({99, 1});
    require(bool(execution), "same execution authority from builder");
    WorkBudget physics(credits);
    WorkContext context{physics, memory};
    const auto expected = stopAt ? ExecutionPhase::interrupted : ExecutionPhase::completed;
    bool requested = false;
    for (unsigned tick = 0; tick < 10000 && execution->report().phase != expected; ++tick) {
        if (execution->pending()) {
            if (host.stopping())
                host.safetyTick(.125, context);
            const auto& pending = *execution->pending();
            execution->acknowledge(
                host.reconcile(pending.execution(), pending.sequence(), context));
            continue;
        }
        if (stopAt && !requested && host.snapshot().time >= *stopAt) {
            if (edit) {
                edit();
                const auto stale = execution->propose(host.observe({1}, context), .125);
                require(!stale.command
                            && stale.update.report.problem.movement == MovementStatus::stale,
                        "Volume edit requests physical interruption");
            } else
                execution->requestInterruption();
            requested = true;
        }
        auto p = execution->propose(host.observe({1}, context), .125);
        require(bool(p.command), "builder execution command");
        auto receipt = host.submit(*p.command, context);
        require(receipt.status == ExecutionReceiptStatus::applied
                    || (p.command->kind() == MovementCommandKind::interrupt
                        && receipt.status == ExecutionReceiptStatus::unknown),
                "builder forces applied or physical stop pending");
        execution->acknowledge(receipt);
    }
    require(execution->report().phase == expected && !host.snapshot().owner,
            "builder observed arrival/interruption");
    if (stopAt)
        require(requested && host.snapshot().state.velocity == Vec3{},
                "requested stop actually occurred");
    if (maintain) {
        const auto actual = host.snapshot();
        for (unsigned step = 0; step < 8; ++step)
            host.idleTick(.125, context);
        require(host.snapshot().state == actual.state && host.snapshot().time > actual.time,
                "actual Volume arrival/stop remains stable under the SAME physical grant");
    }
    return {work.used(), physics.used(), host.physicsSteps};
}
enum class JourneyGoal {
    fixed,
    sampledReachable,
    sampledBlocked
};
Vec3 journeyGoal(JourneyGoal mode, Vec3 reachable, Vec3 blocked, WorkBudget& work) {
    if (mode == JourneyGoal::fixed)
        return reachable;
    const SteeringEpoch epoch{{110, 1}, 0};
    const std::array points{blocked, reachable};
    const bool reaches = mode == JourneyGoal::sampledReachable;
    const SteeringExplorationSample sample{0, reaches ? 0U : 1U};
    const auto chosen = selectSteeringRandomPoint({points, epoch, {111, 1}}, epoch, sample, work);
    require(chosen.target && chosen.target->index == (reaches ? 1U : 0U)
                && chosen.nextOffset == sample.offset + 1,
            "sample one specific destination without substitution");
    return chosen.target->observation.position;
}

void requireUnreachable(NavigationBuild& built) {
    if (built.plan) {
        for (unsigned tick = 0;
             tick < 10000 && built.plan->report().phase == NavigationPhase::planning;
             ++tick)
            built.plan->advance(64);
        require(built.plan->report().phase == NavigationPhase::failed
                    && !built.plan->execution({105, 1}),
                "inaccessible plan publishes no execution");
    } else
        require(built.problem.issue != NavigationIssue::none,
                "inaccessible endpoint explicitly refused");
}

Counts groundUsing(std::string_view strategy, JourneyGoal goal = JourneyGoal::fixed) {
    rgn_tests::GroundScene scene;
    WorkBudget work(credits);
    auto values = settings();
    values.strategy = strategy;
    auto config = resolved(values);
    SearchRegistry registry;
    MovementState initial{{1, 0, 0}, {}, MovementSupport{1}, 0},
        terminal{journeyGoal(goal, {7, 0, 0}, {10, 0, 0}, work), {}, MovementSupport{2}, 0};
    auto built = NavigationBuilder()
                     .body({1}, scene.host)
                     .configuration(config)
                     .search(registry)
                     .movements(scene.choices)
                     .ground(*scene.mesh, scene.host, {.75, 1}, {1000, 1 << 22})
                     .build(initial, terminal, {50, 1}, work, scene.memory);
    if (goal == JourneyGoal::sampledBlocked) {
        requireUnreachable(built);
        return {};
    }
    require(bool(built.plan), "Ground provider composed");
    ForceHost host(scene.host,
                   scene.host,
                   {1},
                   initial,
                   {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::support, 1e-7});
    auto count = apply(*built.plan, host, work, scene.memory);
    require((host.snapshot().state.position - terminal.position).length() <= 1e-6,
            "Ground terminal from forces");
    return count;
}
Counts ground() {
    return groundUsing(searchAlgorithms::aStar);
}
struct NoContacts final : GroundContacts {
    double plane() const noexcept override {
        return -100;
    }
    std::optional<MovementSupport> contact(Vec3, Vec3) const override {
        return {};
    }
    bool covers(const Aabb&) const override {
        return false;
    }
};
// Characterization through CURRENT APIs, not a substitute NavigationSession.
// The planning view is frozen; only liveWorld is edited. Physics integrates
// real forces using the existing host. PMR/grants precede every borrower.
struct SnapshotFixture {
    rgn_tests::TrackingResource memory;
    WorkBudget authority{credits}, physics{credits};
    std::unique_ptr<WorkBudget> planning = std::make_unique<WorkBudget>(credits);
    Line base;
    std::shared_ptr<PhysicalLineGraph> view = std::make_shared<PhysicalLineGraph>(1, base, false);
    rgn_tests::BoxWorld liveWorld;
    NoContacts contacts;
    ForceHost host{liveWorld,
                   contacts,
                   {1},
                   base.states.front(),
                   {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::freeSpace, 1e-7}};
    IncrementalSearchRegistry registry;
    std::unique_ptr<IncrementalSearchSession> search;
    SnapshotFixture() {
        auto made = registry.create(searchAlgorithms::lpaStar,
                                    view,
                                    {{0}, {2}, {81, 1}},
                                    {64, 64, 1 << 20, 1 << 20, 3},
                                    *planning,
                                    memory);
        require(bool(made.session), "snapshot fixture creates real incremental session");
        search = std::move(made.session);
    }
    static IncrementalSearchReport finish(IncrementalSearchSession& search) {
        for (unsigned i = 0; i < 1000; ++i) {
            const auto report = search.advance(1);
            if (report.search.status != SearchStatus::inProgress)
                return report;
        }
        throw std::runtime_error("bounded fixture search did not terminate");
    }
    std::unique_ptr<MovementSequence> prepared() {
        const auto report = finish(*search);
        require(report.search.status == SearchStatus::found, "snapshot path found");
        std::vector<SearchPathStep> path(report.search.pathSize);
        require(search->copyPath(path) == SearchCopyStatus::copied, "whole snapshot path copied");
        auto result = navigation_detail::preparePath(
            path,
            navigation_detail::completePath(report.search),
            {0},
            {2},
            *view->space,
            view->world,
            {base.states.front(), base.states.back(), {1}},
            report.search.revision,
            settings(),
            *planning,
            memory,
            [&] {
                navigation_detail::require(view->revision() == search->report().graph,
                                           NavigationIssue::stale);
                navigation_detail::require(!planning->exhausted(), NavigationIssue::workLimit);
            });
        require(bool(result.sequence), "snapshot physically prepared through common path pipeline");
        return std::move(result.sequence);
    }
    std::unique_ptr<MovementExecution> executable() {
        return std::make_unique<MovementExecution>(prepared(),
                                                   liveWorld,
                                                   nullptr,
                                                   settings().execution,
                                                   settings().checks,
                                                   SourceRevision{82, 1},
                                                   authority,
                                                   memory);
    }
    void changeLive(bool blocking = false) {
        liveWorld.obstacles.push_back(blocking
                                          ? *Aabb::fromCorners({.8, -1, -1}, {1.2, 1, 1})
                                          : *Aabb::fromCorners({100, 100, 100}, {101, 101, 101}));
        ++liveWorld.version.revision;
    }
    IncrementalSearchReport blockPlanning() {
        auto next = std::make_shared<PhysicalLineGraph>(view->version.revision + 1, base, true);
        WorkBudget producer(1000);
        const std::array<SearchState, 3> dirty{{{0}, {1}, {2}}};
        auto changes = SearchChangeSetBuilder().states(dirty).build(
            view->revision(), next->revision(), {3, 4096}, producer, memory);
        auto work = std::make_unique<WorkBudget>(credits);
        require(
            changes.changes
                && search
                       ->update(
                           next, *changes.changes, {{0}, {2}, {81, next->version.revision}}, *work)
                       .accepted(),
            "planning update accepted under its OWN explicit grant");
        planning = std::move(work);
        view = std::move(next);
        return finish(*search);
    }
    void step(MovementExecution& execution) {
        WorkContext context{physics, memory};
        auto proposal = execution.propose(host.observe({1}, context), .125);
        require(proposal.command.has_value(), "real physical command proposed");
        const auto update = execution.acknowledge(host.submit(*proposal.command, context));
        require(update.report.phase == ExecutionPhase::active,
                "physical begin/advance acknowledged");
    }
    void moving(MovementExecution& execution) {
        step(execution);
        step(execution);
        step(execution);
        require(host.snapshot().state.velocity.length() > 0 && host.physicsSteps > 0,
                "body actually moving under applied forces");
    }
    void stop(MovementExecution& execution) {
        WorkContext context{physics, memory};
        const auto old = host.snapshot();
        const auto proposal = execution.propose(host.observe({1}, context), .125);
        require(proposal.command && proposal.command->kind() == MovementCommandKind::interrupt,
                "existing authority proposes current-state stop");
        const auto receipt = host.submit(*proposal.command, context);
        require(receipt.status == ExecutionReceiptStatus::unknown && host.snapshot().owner,
                "accepted interruption not yet physically complete");
        execution.acknowledge(receipt);
        for (unsigned i = 0; i < 100 && execution.pending(); ++i) {
            host.safetyTick(.125, context);
            execution.acknowledge(host.reconcile(
                proposal.command->execution(), proposal.command->sequence(), context));
        }
        const auto actual = host.snapshot();
        require(execution.report().phase == ExecutionPhase::interrupted && !actual.owner
                    && actual.state.velocity == Vec3{},
                "independently observed zero velocity and owner release");
        require(actual.time > old.time && actual.state.position != base.states.back().position,
                "stop uses actual dynamics, not destination snap");
    }
};
void snapshotAdmission() {
    for (bool bindFrozen : {false, true}) {
        SnapshotFixture f;
        auto sequence = f.prepared();
        const auto frozen = f.view;
        f.changeLive();
        const auto before = f.host.snapshot();
        require(f.search->report().search.status == SearchStatus::found
                    && frozen->world.revision() == SourceRevision{7, 1},
                "immutable planning result remains a V1 fact, not a V2 admission");
        MovementExecution execution(std::move(sequence),
                                    bindFrozen ? frozen->world : f.liveWorld,
                                    nullptr,
                                    settings().execution,
                                    settings().checks,
                                    {82, 1},
                                    f.authority,
                                    f.memory);
        WorkContext context{f.physics, f.memory};
        const auto proposal = execution.propose(f.host.observe({1}, context), .125);
        require(!proposal.command
                    && proposal.update.report.problem.movement == MovementStatus::stale,
                "current world OR current observation rejects frozen proposal before begin");
        require(f.host.appliedCommands == 0 && !f.host.snapshot().owner
                    && f.host.snapshot().state == before.state,
                "stale rejection has no physical effects");
    }
}
void snapshotInterruption() {
    SnapshotFixture f;
    auto execution = f.executable();
    f.moving(*execution);
    const auto planning = f.planning->used();
    f.changeLive();
    WorkContext context{f.physics, f.memory};
    const auto stale = execution->propose(f.host.observe({1}, context), .125);
    require(!stale.command && stale.update.report.phase == ExecutionPhase::needsInterruption
                && stale.update.report.problem.movement == MovementStatus::stale
                && f.host.snapshot().owner,
            "live revision change cannot roll back an engaged body");
    f.stop(*execution);
    require(f.planning->used() == planning && f.view->world.revision() == SourceRevision{7, 1},
            "stopping neither mutates frozen planning data nor consumes its grant");
}
void snapshotReceipts() {
    SnapshotFixture f;
    auto execution = f.executable();
    f.moving(*execution);
    WorkContext context{f.physics, f.memory};
    const auto proposal = execution->propose(f.host.observe({1}, context), .125);
    require(bool(proposal.command), "next real advance");
    const auto applied = f.host.submit(*proposal.command, context);
    require(applied.status == ExecutionReceiptStatus::applied, "effects occurred before delivery");
    const auto actual = f.host.snapshot();
    f.changeLive(true);
    require(f.blockPlanning().search.status == SearchStatus::noPath,
            "independent planning repair while physical receipt is pending");
    f.search->cancel();
    execution->acknowledge({proposal.command->execution(),
                            proposal.command->sequence(),
                            ExecutionReceiptStatus::unknown,
                            {},
                            {}});
    const auto waiting = execution->propose(f.host.observe({1}, context), .125);
    require(
        !waiting.command && waiting.update.report.phase == ExecutionPhase::awaitingReceipt
            && execution->pending()->sequence() == proposal.command->sequence()
            && f.host.snapshot().state == actual.state,
        "planning cancellation/unknown receipt does not replay, replace or erase physical effects");
    const auto reconciled = execution->acknowledge(
        f.host.reconcile(proposal.command->execution(), proposal.command->sequence(), context));
    require(reconciled.report.phase == ExecutionPhase::needsInterruption
                && reconciled.report.authority == ExecutionAuthority::owned,
            "actual receipt resolves ownership despite a now-stale world");
    require(f.authority.consume(f.authority.limit() - f.authority.used())
                && !f.authority.consume(1),
            "old navigation execution grant deliberately exhausted before physical stop");
    f.stop(*execution);
    require(
        f.authority.exhausted() && f.authority.used() == f.authority.limit(),
        "repair supplies no replacement navigation grant; physical stop still completes under the independent host grant");
}
void snapshotIsolation() {
    SnapshotFixture f;
    WorkBudget otherWork(credits);
    const auto shared = f.view;
    auto other = f.registry.create(searchAlgorithms::lpaStar,
                                   shared,
                                   {{0}, {2}, {81, 1}},
                                   {64, 64, 1 << 20, 1 << 20, 3},
                                   otherWork,
                                   f.memory);
    require(bool(other.session), "second session shares same immutable physical view");
    auto execution = f.executable();
    f.moving(*execution);
    f.changeLive(true);
    require(f.blockPlanning().search.status == SearchStatus::noPath,
            "first session repaired to blocked snapshot");
    const auto result = SnapshotFixture::finish(*other.session);
    const auto otherCredits = otherWork.used();
    require(result.search.status == SearchStatus::found && result.graph == shared->revision()
                && result.search.cost == 4,
            "second session still solves original snapshot with separate workspace and grant");
    f.search->cancel();
    WorkContext context{f.physics, f.memory};
    execution->propose(f.host.observe({1}, context), .125);
    f.stop(*execution);
    require(
        other.session->report().search.status == SearchStatus::found
            && otherWork.used() == otherCredits,
        "first cancellation and physical stop cannot consume another session's grant or result");
    // Two planning sessions, ONE body authority: no coordination is claimed.
}
void snapshotLifetime() {
    auto root = std::make_shared<SnapshotFixture>();
    std::weak_ptr<SnapshotFixture> weak = root;
    std::weak_ptr<PhysicalLineGraph> graph = root->view;
    auto execution = root->executable();
    // Standard aliasing owner: pins the entire root, including this world,
    // grants and PMR. It does not infer ownership from a naked pointer.
    std::shared_ptr<MovementWorld> worldOwner(root, &root->liveWorld);
    auto* borrowed = root.get();
    root->search.reset();
    root->view.reset();
    require(graph.expired(), "prepared result/execution does not retain retired search graph");
    root.reset();
    require(!weak.expired(), "explicit root owner outlives all borrowed inputs");
    borrowed->moving(*execution);
    execution->requestInterruption();
    borrowed->stop(*execution);
    execution.reset();
    require(borrowed->memory.live == 0, "all prepared/session payload released before PMR owner");
    worldOwner.reset();
    require(weak.expired(), "last root pin releases all dependencies without owner cycle");
}
enum class VolumeComparison {
    none,
    direct,
    smoothed
};
Counts volumeCase(std::optional<double> stopAt,
                  bool edited,
                  std::string_view strategy = searchAlgorithms::aStar,
                  JourneyGoal goal = JourneyGoal::fixed,
                  VolumeComparison comparison = VolumeComparison::none) {
    rgn_tests::TrackingResource memory;
    rgn_tests::BoxVolumeGeometry geometry;
    geometry.solids = {rgn_tests::box({7, 0, 0}, {9, 12, 12})};
    WorkBudget work(credits);
    SparseVolumeBuilder provider;
    auto built = provider.build(geometry,
                                {rgn_tests::box({0, 0, 0}, {16, 16, 16}), {}, {60, 1}},
                                VolumeSettings(3),
                                {1 << 20, 1 << 22, 1 << 20},
                                work,
                                memory);
    require(bool(built.volume), "Volume provider");
    rgn_tests::BoxWorld world;
    world.field = {0, -10, 0};
    world.shape = BodyBoxes({.2, .2, .2});
    world.obstacles = geometry.solids;
    auto model =
        MovementBuilder(demo::flying({100, 100, 100, 10}, {1, 0, 0}, 100)).build({61, 1}).model;
    const std::array<double, 1> times{2};
    const std::array<MovementChoice, 1> choices{{{model, 100, times}}};
    const std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
    auto values = settings();
    values.strategy = strategy;
    if (comparison == VolumeComparison::smoothed)
        values.smoothing = SmoothingSettings{
            std::string(smoothingAlgorithms::greedyShortcut), 64, 16, 4, 4, 1 << 20, 1 << 20};
    auto config = resolved(values);
    SearchRegistry registry;
    MovementState initial{{2, 4, 4}, {}, {}, 0},
        terminal{journeyGoal(goal, {14, 4, 4}, {8, 4, 4}, work), {}, {}, 0};
    const auto before = work.used();
    const auto start = std::chrono::steady_clock::now();
    auto planned = NavigationBuilder()
                       .body({1}, world)
                       .configuration(config)
                       .search(registry)
                       .movements(choices)
                       .volume(*built.volume, variants, {1 << 20, 1 << 20, 1024})
                       .build(initial, terminal, {62, 1}, work, memory);
    if (goal == JourneyGoal::sampledBlocked) {
        requireUnreachable(planned);
        return {};
    }
    require(bool(planned.plan), "Volume movement provider composed");
    if (comparison != VolumeComparison::none) {
        ready(*planned.plan);
        if (comparison == VolumeComparison::smoothed) {
            SmoothingRegistry smoothing;
            const std::array models{model};
            const SmoothingPermissions permissions{
                {63, 1}, models, {}, planned.plan->prepared()->revision()};
            const auto result = planned.plan->smooth(smoothing, permissions, {63, 2}, work);
            require(result.report.status == MovementStatus::ready,
                    "paired A* executes the configured smoothing pass");
        }
        const auto elapsed =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start);
        const auto phases = planned.plan->prepared()->phases();
        double length{}, cost{};
        for (const auto& phase : phases) {
            const auto& request = phase.candidate.request();
            length += (request.terminal.position - request.initial.position).length();
            cost += phase.candidate.program().cost;
        }
        std::printf(
            "volume-comparison mode=%s phases=%zu chord=%.6f cost=%.17g work=%llu peak=%zu elapsed_ms=%.3f\n",
            comparison == VolumeComparison::smoothed      ? "astar-smoothed"
            : strategy == searchAlgorithms::lazyThetaStar ? "lazy-theta"
                                                          : "theta",
            phases.size(),
            length,
            cost,
            static_cast<unsigned long long>(work.used() - before),
            memory.peak,
            elapsed.count());
    }
    NoContacts contacts;
    ForceHost host(world,
                   contacts,
                   {1},
                   initial,
                   {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::freeSpace, 1e-7});
    std::function<void()> edit;
    if (edited)
        edit = [&world] {
            world.obstacles.push_back(*Aabb::fromCorners({100, 100, 100}, {101, 101, 101}));
            ++world.version.revision;
        };
    auto count = apply(*planned.plan, host, work, memory, stopAt, edit, true);
    if (!stopAt)
        require((host.snapshot().state.position - terminal.position).length() <= 1e-6,
                "Volume physical detour, no point teleport");
    else
        require((host.snapshot().state.position - terminal.position).length() > 1,
                "interruption does not claim the destination");
    return count;
}
Counts volume() {
    return volumeCase({}, false);
}
void journeys() {
    for (const auto strategy : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        const auto a = groundUsing(strategy), b = volumeCase({}, false, strategy);
        std::printf(
            "navigation %.*s ground work=%llu physics=%llu steps=%llu; volume work=%llu physics=%llu steps=%llu\n",
            static_cast<int>(strategy.size()),
            strategy.data(),
            static_cast<unsigned long long>(a.navigation),
            static_cast<unsigned long long>(a.physics),
            static_cast<unsigned long long>(a.steps),
            static_cast<unsigned long long>(b.navigation),
            static_cast<unsigned long long>(b.physics),
            static_cast<unsigned long long>(b.steps));
    }
    for (double time : {.25, 4.25, 10.25})
        volumeCase(time, time == 4.25);
}
void randomPointJourneys() {
    const auto strategy = searchAlgorithms::aStar;
    const auto ground = groundUsing(strategy, JourneyGoal::sampledReachable);
    const auto volume = volumeCase({}, false, strategy, JourneyGoal::sampledReachable);
    require(ground.steps > 0 && volume.steps > 0, "sampled goals have observed physical arrivals");
    groundUsing(strategy, JourneyGoal::sampledBlocked);
    volumeCase({}, false, strategy, JourneyGoal::sampledBlocked);
}
WaypointTarget waypointAt(const WaypointCursor& cursor,
                          WaypointRouteRevision stamp,
                          std::size_t index,
                          WaypointStatus status = WaypointStatus::ready) {
    const auto target = cursor.target(stamp);
    require(target.status == status && target.target && target.target->index == index,
            "expected current waypoint");
    return *target.target;
}

WaypointStatus settleStationary(WaypointCursor& cursor,
                                WaypointRouteRevision stamp,
                                Fixture& fixture,
                                Vec3 position,
                                std::uint64_t grant,
                                Vec3 velocity = {}) {
    const MovementState state{position, velocity, {}, 0};
    fixture.line.states.front() = state;
    ++fixture.line.version.revision;
    WorkBudget work(credits);
    auto planned = fixture.builder()
                       .source(fixture.line, {0}, {0})
                       .build(state, state, {100, grant}, work, fixture.memory);
    require(bool(planned.plan), "already-at-goal waypoint plan");
    ready(*planned.plan);
    auto execution = planned.plan->execution({101, grant});
    require(execution && cursor.bind(stamp, *execution) == WaypointStatus::bound
                && cursor.settle(stamp, *execution) == WaypointStatus::awaitingLeg,
            "already at goal still requires observation");
    const auto admitted =
        execution->propose({{1}, fixture.world.revision(), grant, 0, state, {}}, .125);
    require(!admitted.command && admitted.update.report.phase == ExecutionPhase::completed,
            "observed zero-phase admission");
    return cursor.settle(stamp, *execution);
}

void waypointOrder() {
    Fixture fixture;
    const WaypointRouteRevision stamp{{102, 1}, fixture.world.revision()};
    const std::array<Vec3, 3> points{{{0, 0, 0}, {0, 0, 0}, {4, 0, 0}}};
    const std::array<std::size_t, 7> loop{0, 1, 2, 0, 1, 2, 0}, pingPong{0, 1, 2, 1, 0, 1, 2};
    std::uint64_t grant = 1;
    for (const auto order : {WaypointOrder::loop, WaypointOrder::pingPong}) {
        WaypointCursor cursor({points, stamp}, {order, 0, 0}, {1});
        for (const auto index : order == WaypointOrder::loop ? loop : pingPong) {
            const auto target = waypointAt(cursor, stamp, index);
            require(target.position == points[index]
                        && settleStationary(cursor, stamp, fixture, target.position, grant++)
                               == WaypointStatus::advanced,
                    "ordered list, including identical neighboring positions");
        }
        WaypointCursor single({std::span(points).first(1), stamp}, {order, 0, 0}, {1});
        require(settleStationary(single, stamp, fixture, points.front(), grant++)
                    == WaypointStatus::holding,
                "single waypoint holds after arrival");
        waypointAt(single, stamp, 0, WaypointStatus::holding);
    }
    WaypointCursor empty({{}, stamp}, {WaypointOrder::loop, 0, 0}, {1});
    WaypointCursor invalid({points, stamp}, {WaypointOrder::loop, -1, 0}, {1});
    auto malformed = points;
    malformed[1].x = std::numeric_limits<double>::infinity();
    WaypointCursor late({malformed, stamp}, {WaypointOrder::loop, 0, 0}, {1});
    require(empty.target(stamp).status == WaypointStatus::invalidRoute
                && invalid.target(stamp).status == WaypointStatus::invalidSettings
                && settleStationary(late, stamp, fixture, points.front(), grant++)
                       == WaypointStatus::advanced
                && late.target(stamp).status == WaypointStatus::invalidRoute,
            "empty, invalid settings and invalid point addressed without scanning");
}

void waypointReceipts() {
    Fixture fixture;
    const WaypointRouteRevision stamp{{102, 1}, fixture.world.revision()};
    const std::array<Vec3, 2> points{fixture.line.states.back().position, Vec3{6, 0, 0}};
    WaypointCursor cursor({points, stamp}, {WaypointOrder::loop, 1e-6, 1e-6}, {1});
    require(settleStationary(cursor, stamp, fixture, {}, 1) == WaypointStatus::notReached,
            "completion elsewhere cannot advance waypoint");
    require(settleStationary(cursor, stamp, fixture, points.front(), 2, {1, 0, 0})
                == WaypointStatus::notReached,
            "completion above arrival speed cannot advance waypoint");
    WaypointCursor otherBody({points, stamp}, {WaypointOrder::loop, 0, 0}, {2});
    require(settleStationary(otherBody, stamp, fixture, points.front(), 3)
                == WaypointStatus::staleObservation,
            "other body's arrival cannot advance waypoint");
    fixture.line.states.front() = {{0, 0, 0}, {}, {}, 0};
    ++fixture.line.version.revision;
    WorkBudget work(credits);
    auto rejectedPlan = fixture.build(work);
    auto expectedPlan = fixture.build(work);
    require(rejectedPlan.plan && expectedPlan.plan, "waypoint receipt plans");
    ready(*rejectedPlan.plan);
    ready(*expectedPlan.plan);
    auto rejected = rejectedPlan.plan->execution({101, 4});
    auto expected = expectedPlan.plan->execution({101, 5});
    require(rejected && expected && cursor.bind(stamp, *rejected) == WaypointStatus::bound
                && cursor.bind(stamp, *expected) == WaypointStatus::awaitingLeg
                && cursor.settle(stamp, *expected) == WaypointStatus::wrongExecution,
            "only the bound grant can resolve the leg");
    auto deviated = fixture.line.states.front();
    deviated.position.y += 1;
    rejected->propose({{1}, stamp.world, 1, 0, deviated, {}}, .125);
    require(cursor.settle(stamp, *rejected) == WaypointStatus::legFailed,
            "rejected physical admission releases the leg, not the waypoint");
    waypointAt(cursor, stamp, 0);
    require(cursor.bind(stamp, *expected) == WaypointStatus::bound, "explicit retry");
    NoContacts contacts;
    ForceHost host(fixture.world,
                   contacts,
                   {1},
                   fixture.line.states.front(),
                   {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::freeSpace, 1e-7});
    WorkBudget physics(credits);
    WorkContext context{physics, fixture.memory};
    for (unsigned tick = 0; tick < 100 && !expected->arrival(); ++tick) {
        const auto proposal = expected->propose(host.observe({1}, context), .125);
        require(bool(proposal.command), "retry proposes the expected movement");
        const auto receipt = host.submit(*proposal.command, context);
        require(receipt.status == ExecutionReceiptStatus::applied, "host applies movement");
        if (proposal.command->final()) {
            expected->acknowledge(
                {receipt.execution, receipt.sequence, ExecutionReceiptStatus::unknown, {}, {}});
            require(cursor.settle(stamp, *expected) == WaypointStatus::awaitingLeg,
                    "unreported final effect leaves waypoint unchanged");
            waypointAt(cursor, stamp, 0);
        }
        expected->acknowledge(receipt);
    }
    require(expected->arrival().has_value(), "host confirms the retried arrival");
    const WaypointRouteRevision newerRoute{{102, 2}, stamp.world};
    const WaypointRouteRevision newerWorld{stamp.route,
                                           {stamp.world.identity, stamp.world.revision + 1}};
    require(cursor.settle(newerRoute, *expected) == WaypointStatus::staleRoute
                && cursor.target(newerWorld).status == WaypointStatus::staleRoute
                && cursor.settle(stamp, *expected) == WaypointStatus::advanced
                && cursor.settle(stamp, *expected) == WaypointStatus::wrongExecution,
            "revision mismatch cannot use the receipt, and a receipt only advances once");
    waypointAt(cursor, stamp, 1);
}

void visitWaypoint(WaypointCursor& cursor,
                   WaypointRouteRevision stamp,
                   NavigationPlan& plan,
                   ForceHost& host,
                   SourceRevision grant,
                   WorkContext& context) {
    ready(plan);
    auto execution = plan.execution(grant);
    require(execution && cursor.bind(stamp, *execution) == WaypointStatus::bound,
            "bind native waypoint plan");
    const auto before = host.physicsSteps;
    for (unsigned tick = 0; tick < 1000 && !execution->arrival(); ++tick) {
        const auto proposal = execution->propose(host.observe({1}, context), .125);
        require(bool(proposal.command), "native waypoint proposes movement");
        const auto receipt = host.submit(*proposal.command, context);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "native waypoint physically applied");
        execution->acknowledge(receipt);
    }
    require(host.physicsSteps > before && !host.snapshot().owner
                && cursor.settle(stamp, *execution) == WaypointStatus::advanced,
            "advance only after native movement and confirmed release");
}

void unreachableWaypoint(WaypointCursor& cursor,
                         WaypointRouteRevision stamp,
                         const WaypointTarget& target,
                         NavigationBuild& built) {
    requireUnreachable(built);
    require(waypointAt(cursor, stamp, target.index).position == target.position,
            "inaccessible target remains current");
}

void waypointGround() {
    rgn_tests::GroundScene scene;
    const WaypointRouteRevision stamp{{102, 1}, scene.host.revision()};
    const std::array<Vec3, 3> points{{{7, 0, 0}, {1, 0, 0}, {10, 0, 0}}};
    WaypointCursor cursor({points, stamp}, {WaypointOrder::loop, 1e-6, 1e-6}, {1});
    const auto config = resolved(settings());
    SearchRegistry registry;
    const MovementState initial{points[1], {}, MovementSupport{1}, 0};
    ForceHost host(scene.host,
                   scene.host,
                   {1},
                   initial,
                   {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::support, 1e-7});
    WorkBudget physics(credits);
    WorkContext context{physics, scene.memory};
    for (std::size_t index = 0; index < points.size(); ++index) {
        const auto target = waypointAt(cursor, stamp, index);
        WorkBudget work(credits);
        auto built = NavigationBuilder()
                         .body({1}, scene.host)
                         .configuration(config)
                         .search(registry)
                         .movements(scene.choices)
                         .ground(*scene.mesh, scene.host, {.75, 1}, {1000, 1 << 22})
                         .build(host.snapshot().state,
                                {target.position, {}, MovementSupport{index == 0 ? 2U : 1U}, 0},
                                {103, index + 1},
                                work,
                                scene.memory);
        if (index == points.size() - 1)
            unreachableWaypoint(cursor, stamp, target, built);
        else {
            require(bool(built.plan), "native Ground waypoint plan");
            visitWaypoint(cursor, stamp, *built.plan, host, {104, index + 1}, context);
        }
    }
}

void waypointVolume() {
    rgn_tests::TrackingResource memory;
    rgn_tests::BoxVolumeGeometry geometry;
    geometry.solids = {rgn_tests::box({7, 0, 0}, {9, 12, 12})};
    WorkBudget providerWork(credits);
    auto volume =
        SparseVolumeBuilder().build(geometry,
                                    {rgn_tests::box({0, 0, 0}, {16, 16, 16}), {}, {60, 1}},
                                    VolumeSettings(3),
                                    {1 << 20, 1 << 22, 1 << 20},
                                    providerWork,
                                    memory);
    require(bool(volume.volume), "native Volume waypoint geometry");
    rgn_tests::BoxWorld world;
    world.shape = BodyBoxes({.2, .2, .2});
    world.obstacles = geometry.solids;
    const auto model =
        MovementBuilder(demo::flying({100, 100, 100, 10}, {1, 0, 0}, 100)).build({61, 1}).model;
    const std::array<double, 1> times{2};
    const std::array<MovementChoice, 1> choices{{{model, 100, times}}};
    const std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
    const WaypointRouteRevision stamp{{102, 1}, world.revision()};
    const std::array<Vec3, 3> points{{{14, 4, 4}, {2, 4, 4}, {8, 4, 4}}};
    WaypointCursor cursor({points, stamp}, {WaypointOrder::pingPong, 1e-6, 1e-6}, {1});
    const auto config = resolved(settings());
    SearchRegistry registry;
    NoContacts contacts;
    ForceHost host(world,
                   contacts,
                   {1},
                   {points[1], {}, {}, 0},
                   {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::freeSpace, 1e-7});
    WorkBudget physics(credits);
    WorkContext context{physics, memory};
    for (std::size_t index = 0; index < points.size(); ++index) {
        const auto target = waypointAt(cursor, stamp, index);
        WorkBudget work(credits);
        auto built = NavigationBuilder()
                         .body({1}, world)
                         .configuration(config)
                         .search(registry)
                         .movements(choices)
                         .volume(*volume.volume, variants, {1 << 20, 1 << 20, 1024})
                         .build(host.snapshot().state,
                                {target.position, {}, {}, 0},
                                {103, index + 1},
                                work,
                                memory);
        if (index == points.size() - 1)
            unreachableWaypoint(cursor, stamp, target, built);
        else {
            require(bool(built.plan), "native Volume waypoint plan");
            visitWaypoint(cursor, stamp, *built.plan, host, {104, index + 1}, context);
        }
    }
}

struct CorridorWorld final : BoxBodyWorld, MovementRouteClearanceProvider {
    CorridorWorld() : BoxBodyWorld({1}, {7, 1}, {0, -10, 0}, {.2, .5, .2}, true, 0, 20) {}
    MovementRouteClearance
    clearance(const MovementCandidate& candidate, MovementTrajectory&, WorkContext&) override {
        const auto& request = candidate.request();
        return {SearchSourceStatus::ready,
                request.initial.position.z > 0 || request.terminal.position.z > 0 ? 1.0 : .25};
    }
};

struct CorridorFixture {
    CorridorWorld world;
    SearchRegistry search;
    rgn_tests::TrackingResource memory;
    std::vector<DeclaredMovementNode> nodes;
    std::shared_ptr<MovementSource> source;
    DeclaredMovementSourceStatistics sourceMemory;

    explicit CorridorFixture(WorkBudget& work, unsigned sections = 1) {
        const auto model =
            MovementBuilder(demo::dashing({20, 40, 20, 10}, {1, 0, 0})).build({105, 1}).model;
        std::vector<DeclaredMovementEdge> edges;
        std::vector<DeclaredMovementModel> models;
        nodes.reserve(3 * sections + 1);
        edges.reserve(4 * sections);
        models.reserve(4 * sections);
        const auto state = [](double x, double z) -> MovementState {
            return {{x, 0, z}, {}, {}, 0};
        };
        for (unsigned section = 0; section < sections; ++section) {
            const auto node = nodes.size();
            const auto edge = edges.size();
            const auto x = 4.0 * section;
            const auto start = state(x, 0);
            const auto narrow = state(x + 2, 0);
            const auto wide = state(x + 2, 2);
            const auto end = state(x + 4, 0);
            nodes.insert(nodes.end(),
                         {{start, edge, 2}, {narrow, edge + 2, 1}, {wide, edge + 3, 1}});
            edges.insert(edges.end(),
                         {{{node + 1}, edge},
                          {{node + 2}, edge + 1},
                          {{node + 3}, edge + 2},
                          {{node + 3}, edge + 3}});
            models.insert(models.end(),
                          {{model, start, narrow, 1},
                           {model, start, wide, 2},
                           {model, narrow, end, 1},
                           {model, wide, end, 2}});
        }
        nodes.push_back({state(4.0 * sections, 0), edges.size(), 0});
        auto offered =
            makeDeclaredMovementSource({106, 1}, {1}, nodes, edges, models, 4 << 20, work, memory);
        require(offered.status == MovementStatus::ready, "two declared corridor candidates");
        sourceMemory = offered.statistics;
        source = std::move(offered.source);
    }

    NavigationBuild
    plan(const NavigationConfiguration& configuration, MovementWorld& host, WorkBudget& work) {
        return NavigationBuilder()
            .body({1}, host)
            .configuration(configuration)
            .search(search)
            .source(*source, {}, {nodes.size() - 1})
            .build(nodes.front().state, nodes.back().state, {106, 2}, work, memory);
    }
};

void profileCorridor(std::string_view mode, unsigned sections, unsigned repetitions) {
    require(mode == "model" || mode == "fastest" || mode == "clearance", "corridor profile mode");
    require(sections > 0 && sections <= 512 && repetitions > 0, "bounded corridor profile size");
    auto values = settings();
    values.sequence.maximumPhases = 2 * sections;
    const bool wide = mode == "clearance";
    if (wide)
        values.routePreference = MovementRoutePreference{MovementRouteMode::clearance, 1};
    else if (mode == "fastest")
        values.routePreference = MovementRoutePreference{MovementRouteMode::fastest};
    const auto configuration = resolved(values);
    std::uint64_t workUsed{}, expansions{}, allocations{};
    std::size_t sourceBytes{}, searchPeak{}, retained{}, peak{};
    std::chrono::steady_clock::duration planningTime{};
    for (unsigned repeat = 0; repeat < repetitions; ++repeat) {
        WorkBudget work(credits);
        CorridorFixture fixture(work, sections);
        const auto start = std::chrono::steady_clock::now();
        auto built = fixture.plan(configuration, fixture.world, work);
        require(bool(built.plan), "scaled corridor opens");
        ready(*built.plan);
        planningTime += std::chrono::steady_clock::now() - start;
        const auto& report = built.plan->report();
        const auto* sequence = built.plan->prepared();
        require(sequence && sequence->phases().size() == 2 * sections
                    && sequence->cost() == (wide ? 4.0 : 2.0) * sections
                    && report.search.cost == (wide ? 0 : 2.0 * sections),
                "scaled route preserves exact objective and physical model costs");
        workUsed += work.used();
        expansions += report.search.statistics.expansions;
        allocations += fixture.memory.allocations;
        sourceBytes = std::max(sourceBytes, fixture.sourceMemory.residentBytes);
        searchPeak = std::max(searchPeak, report.search.statistics.peakBytes);
        retained = std::max(retained, fixture.memory.live);
        peak = std::max(peak, fixture.memory.peak);
    }
    std::printf(
        "corridor sections=%u trials=%u work=%llu expansions=%llu allocations=%llu source=%zu search_peak=%zu retained=%zu peak=%zu\n",
        sections,
        repetitions,
        static_cast<unsigned long long>(workUsed),
        static_cast<unsigned long long>(expansions),
        static_cast<unsigned long long>(allocations),
        sourceBytes,
        searchPeak,
        retained,
        peak);
    std::printf("planning_ms=%.6f\n",
                std::chrono::duration<double, std::milli>(planningTime).count());
}

void checkCorridor(CorridorFixture& fixture,
                   const NavigationConfiguration& configuration,
                   bool wide,
                   double objective,
                   WorkBudget& work) {
    auto built = fixture.plan(configuration, fixture.world, work);
    require(bool(built.plan), "configure physical route selection");
    ready(*built.plan);
    const auto* route = built.plan->prepared();
    require(route && route->phases().size() == 2 && built.plan->report().search.cost == objective
                && route->phases().front().candidate.request().terminal.position.z == (wide ? 2 : 0)
                && route->cost() == (wide ? 4 : 2),
            "search objective chooses the expected corridor while model costs stay intact");
}

void corridorModes() {
    WorkBudget work(credits);
    CorridorFixture fixture(work);
    auto config = settings();
    config.routePreference = MovementRoutePreference{MovementRouteMode::fastest};
    checkCorridor(fixture, resolved(config), false, 2, work);
    config.routePreference = MovementRoutePreference{MovementRouteMode::clearance, 1};
    checkCorridor(fixture, resolved(config), true, 0, work);
    config.routePreference = MovementRoutePreference{MovementRouteMode::balanced, 1, 4};
    checkCorridor(fixture, resolved(config), true, 4, work);
    config.routePreference = MovementRoutePreference{MovementRouteMode::balanced, 1, .5};
    checkCorridor(fixture, resolved(config), false, 2.75, work);
}

class HostRouteObjective final : public MovementRouteObjective {
public:
    explicit HostRouteObjective(double narrowCost) : narrowCost_(narrowCost) {}
    MovementRouteCost score(const MovementCandidate& candidate,
                            const MovementModel&,
                            MovementTrajectory&,
                            MovementWorld&,
                            WorkContext&) const override {
        const auto& request = candidate.request();
        return {SearchSourceStatus::ready,
                request.initial.position.z > 0 || request.terminal.position.z > 0 ? .5
                                                                                  : narrowCost_};
    }

private:
    const double narrowCost_;
};

void corridorCustom() {
    WorkBudget work(credits);
    CorridorFixture fixture(work);
    auto objective = std::make_shared<const HostRouteObjective>(7);
    auto input = NavigationConfigurationBuilder()
                     .common(settings(), {40, 1})
                     .requestPolicy(allow)
                     .capture({256, 8, 8, 8, 8, 8192}, work, fixture.memory);
    require(bool(input.input), "captured common route settings");
    const auto build = [&] {
        NavigationProfileBuilder profile(
            std::move(*input.input), {41, 1}, {42, 1}, {256, 8, 8192}, work, fixture.memory);
        profile.routing().preference(objective);
        objective.reset();
        return profile.build({256, {}}, work, fixture.memory);
    }();
    require(build.profile
                && build.profile->configuration.origins().routePreference
                       == ConfigurationOrigin::profile,
            "fluent profile owns the custom choice after its builder retires");
    checkCorridor(fixture, build.profile->configuration, true, 1, work);
}

void corridorRefusals() {
    WorkBudget work(credits);
    CorridorFixture fixture(work);
    auto config = settings();
    config.routePreference = MovementRoutePreference{MovementRouteMode::clearance, 1};
    rgn_tests::BoxWorld noClearance;
    auto refused = fixture.plan(resolved(config), noClearance, work);
    require(!refused.plan && refused.problem.issue == NavigationIssue::unsupported,
            "clearance requires an explicit host capability");
    config.routePreference = std::make_shared<const HostRouteObjective>(-1);
    auto built = fixture.plan(resolved(config), fixture.world, work);
    require(bool(built.plan), "custom validates costs while scoring each physical phase");
    const auto report = built.plan->advance(32);
    require(report.phase == NavigationPhase::failed
                && report.search.status == SearchStatus::invalidSource && !built.plan->prepared(),
            "negative native host score does not publish a route");
}

void corridorSmoothing() {
    WorkBudget work(credits);
    CorridorFixture fixture(work);
    SmoothingRegistry smoothing;
    auto values = settings();
    values.smoothing = SmoothingSettings{
        std::string(smoothingAlgorithms::greedyShortcut), 16, 4, 4, 4, 1 << 16, 1 << 16};
    values.routePreference = MovementRoutePreference{MovementRouteMode::clearance, 1};
    const auto configuration = resolved(values);
    auto built = fixture.plan(configuration, fixture.world, work);
    require(bool(built.plan), "clearance route can be smoothed explicitly");
    ready(*built.plan);
    const auto* original = built.plan->prepared();
    require(original && original->phases().size() == 2, "wide two-phase input");
    const std::array models{original->phases().front().model};
    const SmoothingPermissions permissions{{107, 1}, models, {}, original->revision()};
    const auto shortcut = [&](const NavigationConfiguration& config) {
        return NavigationBuilder()
            .body({1}, fixture.world)
            .configuration(config)
            .smooth(smoothing, *original, permissions, nullptr, {107, 2}, work, fixture.memory);
    };
    values.routePreference.reset();
    const auto unprotected = shortcut(resolved(values));
    require(unprotected.report.changed && unprotected.sequence
                && unprotected.sequence->phases().size() == 1,
            "direct shortcut is physically valid before applying clearance preference");
    const auto direct = shortcut(configuration);
    require(direct.report.status == MovementStatus::refused && !direct.sequence,
            "direct smoothing refuses the increased deficit");
    const auto owned = built.plan->smooth(smoothing, permissions, {107, 3}, work);
    require(owned.report.status == MovementStatus::refused && !owned.accepted()
                && built.plan->prepared() == original,
            "owned smoothing preserves the admitted proposal on a worse score");
}

void corridorIncremental() {
    WorkBudget work(credits);
    rgn_tests::TrackingResource memory;
    const auto current = std::make_shared<rgn_tests::BoxWorld>();
    const auto snapshot = std::make_shared<rgn_tests::BoxWorld>();
    const auto source = std::make_shared<Line>();
    source->model =
        MovementBuilder(demo::dashing({20, 40, 20, 10}, {2, 0, 0})).build({108, 1}).model;
    auto values = settings();
    values.strategy = searchAlgorithms::lpaStar;
    values.incremental = NavigationIncrementalResources{1 << 20, 64};
    values.routePreference = MovementRoutePreference{MovementRouteMode::fastest};
    IncrementalSearchRegistry registry;
    auto built = NavigationBuilder()
                     .body({1}, current)
                     .planning(snapshot)
                     .configuration(resolved(values))
                     .search(registry)
                     .source(source, {0}, {2})
                     .buildSession(source->states.front(),
                                   source->states.back(),
                                   {{10, 1}, {108, 1}, {109, 1}},
                                   work,
                                   memory);
    require(bool(built.session), "incremental path accepts the same route objective");
    const auto report = built.session->advance(32);
    require(report.phase == NavigationSessionPhase::ready && built.session->prepared()
                && report.search.search.cost == 4 && built.session->prepared()->cost() == 8,
            "incremental objective is replayed independently of the model cost");
}

void validity() {
    {
        Fixture f;
        WorkBudget work(credits);
        auto built = f.build(work);
        ++f.world.version.revision;
        built.plan->advance(1);
        require(built.plan->report().problem.issue == NavigationIssue::stale
                    && !built.plan->takeSequence(),
                "world invalidation never publishes");
    }
    {
        Fixture f;
        WorkBudget work(credits);
        auto built = f.build(work);
        ++f.line.version.revision;
        built.plan->advance(1);
        require(built.plan->report().problem.issue == NavigationIssue::stale,
                "source invalidation");
    }
    {
        Fixture f;
        WorkBudget work(credits);
        auto built = f.build(work);
        const auto before = work.used();
        built.plan->cancel();
        require(built.plan->advance(1).phase == NavigationPhase::cancelled && work.used() == before
                    && !built.plan->execution({1, 1}),
                "cancel never actuates or renews work");
    }
    {
        Fixture f;
        WorkBudget work(credits);
        auto built = f.build(work);
        f.line.callback = [&](auto&) { built.plan->advance(1); };
        built.plan->advance(64);
        require(built.plan->report().problem.issue == NavigationIssue::invalidInput
                    && !built.plan->takeSequence(),
                "ignored reentrance latched without deleting a live callback");
    }
    {
        Fixture f;
        WorkBudget work(credits);
        auto changed = f.line.states.back();
        changed.velocity.x = 1;
        require(
            f.builder().build(f.line.states.front(), changed, {12, 1}, work, f.memory).problem.issue
                == NavigationIssue::invalidInput,
            "exact complete source anchors");
    }
}
struct Measure {
    std::uint64_t work;
    std::size_t allocations, path, assembly, retained, control;
};
Measure measured() {
    Fixture f;
    WorkBudget work(credits);
    auto built = f.build(work);
    ready(*built.plan);
    const auto r = built.plan->report();
    require(r.peakPathBytes <= f.config.values().maximumPathBytes
                && r.peakAssemblyBytes <= f.config.values().sequence.maximumScratchBytes
                && r.sequence.residentBytes <= f.config.values().sequence.maximumRetainedBytes,
            "all component memory caps observable and respected");
    require(f.memory.live == r.sequence.residentBytes,
            "planning workspace and source borrowers retired before ready");
    return {work.used(),
            f.memory.allocations,
            r.peakPathBytes,
            r.peakAssemblyBytes,
            r.sequence.residentBytes,
            r.controlBytes};
}
void resources() {
    {
        Fixture f;
        WorkBudget work(0);
        auto configured = f.builder();
        const auto missing =
            configured.open(agent({1}).from(f.line.states.front()), {12, 1}, work, f.memory);
        const auto wrongBody =
            configured.open(agent({2}).from(f.line.states.front()).goal(f.line.states.back()),
                            {12, 1},
                            work,
                            f.memory);
        require(!missing.plan && !wrongBody.plan
                    && missing.problem.issue == NavigationIssue::invalidInput
                    && wrongBody.problem.issue == NavigationIssue::invalidInput && !work.used()
                    && !work.exhausted() && !f.memory.live,
                "incomplete or mismatched agent request is refused before work or allocation");
    }
    const auto needed = measured();
    {
        Fixture f;
        WorkBudget work(needed.work);
        auto built = f.build(work);
        ready(*built.plan);
        require(work.used() == needed.work, "exact cumulative composition grant");
    }
    {
        Fixture f;
        WorkBudget work(needed.work - 1);
        auto built = f.build(work);
        require(bool(built.plan), "one-less builds before exhaustion");
        for (unsigned i = 0; i < 100 && built.plan->report().phase == NavigationPhase::planning;
             ++i)
            built.plan->advance(64);
        require(built.plan->report().phase == NavigationPhase::failed
                    && !built.plan->takeSequence(),
                "no partial sequence when one credit short");
    }
    for (unsigned cap = 0; cap < 3; ++cap) {
        Fixture f;
        auto values = settings();
        if (cap == 0)
            values.maximumPathBytes = 0;
        if (cap == 1)
            values.sequence.maximumScratchBytes = 0;
        if (cap == 2)
            values.sequence.maximumRetainedBytes = 0;
        f.config = resolved(values);
        WorkBudget work(credits);
        auto built = f.build(work);
        require(bool(built.plan), "source state access needs no scratch");
        for (unsigned i = 0; i < 100 && built.plan->report().phase == NavigationPhase::planning;
             ++i)
            built.plan->advance(64);
        require(built.plan->report().phase == NavigationPhase::failed
                    && !built.plan->takeSequence(),
                "path/assembly/result caps do not silently grow");
        built.plan.reset();
        require(f.memory.live == 0, "failed attempt releases workspace");
    }
    for (std::size_t index = 0; index < needed.allocations; ++index) {
        Fixture f;
        f.memory.successfulLimit = index;
        WorkBudget work(credits);
        auto built = f.build(work);
        if (built.plan) {
            for (unsigned i = 0; i < 100 && built.plan->report().phase == NavigationPhase::planning;
                 ++i)
                built.plan->advance(64);
            require(built.plan->report().phase == NavigationPhase::failed
                        && !built.plan->takeSequence(),
                    "allocation failure never retries");
        }
        built.plan.reset();
        require(f.memory.live == 0, "every allocator failure releases borrowers and owners");
    }
    {
        Fixture f;
        WorkBudget work(credits);
        f.line.stateCallback = [](auto& context) {
            try {
                std::pmr::vector<int> temporary(&context.memory);
                temporary.resize(2 << 20);
            } catch (const std::bad_alloc&) {}
        };
        auto built = f.build(work);
        require(!built.plan && built.problem.issue == NavigationIssue::memoryLimit
                    && f.memory.live == 0,
                "source cannot hide exhausted temporary memory during admission");
    }
    std::printf(
        "navigation composed work=%llu allocations=%zu configuration_bytes=%zu path=%zu assembly=%zu retained=%zu control=%zu\n",
        static_cast<unsigned long long>(needed.work),
        needed.allocations,
        sizeof(NavigationConfiguration),
        needed.path,
        needed.assembly,
        needed.retained,
        needed.control);
}
std::shared_ptr<const MovementModel> partialHold() {
    auto built = MovementBuilder()
                     .kinematics({20, 40, 20, 10}, MovementMetric::spatial)
                     .objective({1, 0, 0})
                     .contacts(MovementContact::endpointSupport, EndpointSupport::forbidden)
                     .velocityTransfer({})
                     .controlAcceleration(40)
                     .build({301, 1});
    require(bool(built.model), "host-declared stationary phase model");
    return built.model;
}
struct ExcursionHold final : MovementModel {
    SourceRevision revision() const noexcept override {
        return {301, 2};
    }
    MovementPrediction predict(const MovementRequest&, Vec3, WorkContext&) const override {
        return {MovementStatus::ready,
                MovementRefusal::none,
                {{}, {}, 1, 0, MovementContact::endpointSupport, 0}};
    }
    MovementSampleResult
    sample(const MovementCandidate& candidate, double elapsed, WorkContext&) const override {
        const auto& request = candidate.request();
        const auto t = elapsed / request.duration;
        const auto u = t * (1 - t);
        const auto speed = 2 * u * (1 - 2 * t) / request.duration;
        const auto acceleration = (2 - 12 * u) / (request.duration * request.duration);
        return {MovementStatus::ready,
                {request.initial.position + Vec3{0, 0, u * u},
                 {0, 0, speed},
                 {0, 0, acceleration},
                 request.initial.hostState}};
    }
    MovementBoundsResult
    bounds(const MovementCandidate& candidate, double, double, WorkContext&) const override {
        const auto p = candidate.request().initial.position;
        return {MovementStatus::ready, Aabb::fromCorners(p, p + Vec3{0, 0, 1})};
    }
};
void separateGoal(Fixture& fixture) {
    fixture.world.obstacles.push_back(*Aabb::fromCorners({3, -1, -1}, {3.5, 1, 1}));
}
NavigationReport finishPlan(NavigationPlan& plan) {
    for (unsigned i = 0; i < 100 && plan.report().phase == NavigationPhase::planning; ++i)
        plan.advance(1);
    return plan.report();
}
void profilePartial(std::string_view mode, unsigned states, unsigned repetitions) {
    const bool partial = mode == "missing-data";
    require((partial || mode == "exact" || mode == "disabled") && states >= 3 && repetitions > 0
                && repetitions <= 64,
            "partial profile mode, state count and repetitions");
    auto values = settings();
    require(states <= values.sequence.maximumPhases, "profile stays inside the sequence quota");
    if (mode != "disabled")
        values.partialRoute =
            NavigationPartialSettings{NavigationPartialMode::missingData, partialHold(), 2, .5};
    using Clock = std::chrono::steady_clock;
    struct Counters {
        std::uint64_t planning, execution, physical, expansions;
        std::size_t pathPeak, searchPeak, planPeak, planAllocations, planRetained, controlBytes,
            totalPeak, totalAllocations;
        bool operator==(const Counters&) const = default;
    };
    std::optional<Counters> reference;
    std::vector<double> planningTime, executionTime;
    planningTime.reserve(repetitions);
    executionTime.reserve(repetitions);
    for (unsigned run = 0; run <= repetitions; ++run) {
        Fixture fixture;
        fixture.line.states.clear();
        fixture.line.states.reserve(states);
        for (unsigned index = 0; index < states; ++index)
            fixture.line.states.push_back({{2. * index, 0, 0}, {}, {}, 0});
        if (partial)
            fixture.line.unavailableExpansion = SearchState{states - 2};
        fixture.config = resolved(values);
        auto builder = fixture.builder().source(fixture.line, {0}, {states - 1});
        WorkBudget work(credits);
        const auto initial = fixture.line.states.front();
        const auto target = fixture.line.states.back();
        const auto expected = fixture.line.states[states - (partial ? 2 : 1)];
        NoContacts contacts;
        ForceHost host{
            fixture.world,
            contacts,
            {1},
            initial,
            {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::freeSpace, 1e-7}};
        const auto start = Clock::now();
        auto built = builder.build(initial, target, {300, 1}, work, fixture.memory);
        require(bool(built.plan), "profile plan opens");
        auto report = built.plan->report();
        for (unsigned step = 0; report.phase == NavigationPhase::planning && step < states; ++step)
            report = built.plan->advance(64);
        const auto prepared = Clock::now();
        require(report.phase == NavigationPhase::ready && bool(report.partialRoute) == partial
                    && report.search.status
                           == (partial ? SearchStatus::missingData : SearchStatus::found)
                    && built.plan->prepared()->phases().size() == states - 1
                    && built.plan->prepared()->request().terminal == expected,
                "profile matches its route, hold and phase count");
        const auto planning = work.used();
        const auto planPeak = fixture.memory.peak;
        const auto planAllocations = fixture.memory.allocations;
        const auto planRetained = fixture.memory.live;
        const auto executionStart = Clock::now();
        const auto executed = apply(*built.plan, host, work, fixture.memory);
        const auto finished = Clock::now();
        require((host.snapshot().state.position - expected.position).length()
                    <= values.execution.positionTolerance,
                "profile receives the expected physical endpoint");
        const Counters sample{planning,
                              work.used() - planning,
                              executed.physics,
                              report.search.statistics.expansions,
                              report.peakPathBytes,
                              report.search.statistics.peakBytes,
                              planPeak,
                              planAllocations,
                              planRetained,
                              report.controlBytes,
                              fixture.memory.peak,
                              fixture.memory.allocations};
        if (reference)
            require(sample == *reference, "profile resource counters remain deterministic");
        else
            reference = sample;
        if (run) {
            using Microseconds = std::chrono::duration<double, std::micro>;
            planningTime.push_back(Microseconds(prepared - start).count());
            executionTime.push_back(Microseconds(finished - executionStart).count());
        }
        built.plan.reset();
        require(fixture.memory.live == 0, "profile retires all tracked memory");
    }
    std::ranges::sort(planningTime);
    std::ranges::sort(executionTime);
    const auto& result = *reference;
    const auto p95 = (95 * repetitions + 99) / 100 - 1;
    std::printf(
        "partial profile mode=%.*s states=%u repetitions=%u planning_us=%.1f planning_p95_us=%.1f execution_us=%.1f execution_p95_us=%.1f planning=%llu execution=%llu physical=%llu expansions=%llu path_peak=%zu search_peak=%zu plan_peak=%zu plan_allocations=%zu plan_retained=%zu control_bytes=%zu total_peak=%zu total_allocations=%zu\n",
        int(mode.size()),
        mode.data(),
        states,
        repetitions,
        planningTime[planningTime.size() / 2],
        planningTime[p95],
        executionTime[executionTime.size() / 2],
        executionTime[p95],
        static_cast<unsigned long long>(result.planning),
        static_cast<unsigned long long>(result.execution),
        static_cast<unsigned long long>(result.physical),
        static_cast<unsigned long long>(result.expansions),
        result.pathPeak,
        result.searchPeak,
        result.planPeak,
        result.planAllocations,
        result.planRetained,
        result.controlBytes,
        result.totalPeak,
        result.totalAllocations);
}
void partialPreparation() {
    for (const auto strategy : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        Fixture fixture;
        auto values = settings();
        values.strategy = strategy;
        values.partialRoute =
            NavigationPartialSettings{NavigationPartialMode::disconnected, partialHold(), 1, .5};
        fixture.config = resolved(values);
        WorkBudget completeWork(credits);
        auto complete = fixture.build(completeWork);
        require(bool(complete.plan), "opt-in full goal plan opens");
        const auto completeReport = finishPlan(*complete.plan);
        require(completeReport.phase == NavigationPhase::ready
                    && completeReport.search.status == SearchStatus::found
                    && !completeReport.partialRoute
                    && complete.plan->prepared()->request().terminal == fixture.line.states.back(),
                "the exact route keeps priority when a partial route is allowed");
        complete.plan.reset();
        auto exactOnly = values;
        exactOnly.partialRoute.reset();
        fixture.config = resolved(exactOnly);
        WorkBudget exactOnlyWork(credits);
        auto ordinary = fixture.build(exactOnlyWork);
        require(ordinary.plan && finishPlan(*ordinary.plan).phase == NavigationPhase::ready
                    && exactOnlyWork.used() == completeWork.used()
                    && ordinary.plan->report().search.statistics.peakBytes
                           == completeReport.search.statistics.peakBytes,
                "complete search spends the same work and graph memory with opt-in");
        ordinary.plan.reset();

        separateGoal(fixture);
        fixture.config = resolved(values);
        WorkBudget work(credits);
        auto built = fixture.build(work);
        require(bool(built.plan), "partial source opens with a known disconnected goal");
        const auto report = finishPlan(*built.plan);
        if (!report.partialRoute)
            std::fprintf(stderr,
                         "partial preparation phase=%d issue=%d search=%d movement=%d\n",
                         int(report.phase),
                         int(report.problem.issue),
                         int(report.search.status),
                         int(report.problem.movement));
        require(report.phase == NavigationPhase::ready && report.partialRoute
                    && report.search.status == SearchStatus::noPath
                    && report.partialRoute->cause == SearchStatus::noPath
                    && report.partialRoute->originalGoal == fixture.line.states.back()
                    && report.partialRoute->stop == fixture.line.states[1]
                    && report.partialRoute->routeCost == 2,
                "a blocked exact destination publishes its separate stationary stop");
        const auto* sequence = built.plan->prepared();
        require(sequence && sequence->phases().size() == 2
                    && sequence->request().terminal == report.partialRoute->stop
                    && sequence->phases().back().model == values.partialRoute->hold
                    && sequence->phases().back().candidate.request().initial
                           == report.partialRoute->stop
                    && sequence->cost() == 3,
                "the same physical sequence contains the one original edge and a validated hold");
        NoContacts contacts;
        ForceHost host{
            fixture.world,
            contacts,
            {1},
            fixture.line.states.front(),
            {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::freeSpace, 1e-7}};
        apply(*built.plan, host, work, fixture.memory);
        const auto actual = host.snapshot();
        require((actual.state.position - report.partialRoute->stop.position).length()
                        <= values.execution.positionTolerance
                    && actual.state.velocity.length() <= values.execution.velocityTolerance
                    && !actual.owner && actual.time >= 3
                    && actual.state != report.partialRoute->originalGoal,
                "actual host completes the hold and releases the same authority at the stop");
    }
}
void partialResume(bool exerciseRefusals) {
    Fixture fixture;
    auto values = settings();
    const auto hold = partialHold();
    values.partialRoute =
        NavigationPartialSettings{NavigationPartialMode::missingData, hold, 1, .5};
    fixture.config = resolved(values);
    fixture.line.unavailableExpansion = SearchState{1};
    WorkBudget firstWork(credits), nextWork(credits), physics(credits);
    WorkContext physical{physics, fixture.memory};
    auto first = fixture.build(firstWork);
    require(first.plan && finishPlan(*first.plan).partialRoute && !first.plan->takeSequence(),
            "partial preparation requires a transfer that preserves its goal");
    const auto partial = *first.plan->report().partialRoute;
    const auto settings = ForceBodySettings{
        2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::freeSpace, 1e-7};
    NoContacts contacts;
    ForceHost host(fixture.world, contacts, {1}, fixture.line.states.front(), settings);
    constexpr SourceRevision firstOwner{99, 1};
    auto execution = first.plan->execution(firstOwner);
    require(execution && !NavigationPartialContinuation::capture(*execution),
            "preparation and transfer alone cannot certify a stopped observation");
    first.plan.reset();
    for (unsigned tick = 0; tick < 100 && execution->report().phase != ExecutionPhase::completed;
         ++tick) {
        const auto proposed = execution->propose(host.observe({1}, physical), .125);
        require(proposed.command && !NavigationPartialContinuation::capture(*execution),
                "the body can only finish after the receipt");
        const auto receipt = host.submit(*proposed.command, physical);
        require(receipt.status == ExecutionReceiptStatus::applied
                    && !NavigationPartialContinuation::capture(*execution),
                "a release on the host alone cannot publish the proof");
        execution->acknowledge(receipt);
    }
    require(!execution->arrival() && !NavigationStop::capture(*execution),
            "the partial terminal proves neither the original arrival nor an interruption");
    const auto continuation = NavigationPartialContinuation::capture(*execution);
    const auto previous = host.snapshot();
    require(
        continuation && continuation->stop().observation().version == previous.version
            && continuation->stop().observation().state == partial.stop
            && continuation->originalGoal() == partial.originalGoal
            && continuation->stop().executionRevision() == firstOwner && host.canPublishScene(),
        "the terminal receipt certifies the released, observed state and the exact original target");
    execution.reset();

    ++fixture.world.version.revision;
    ++fixture.line.version.revision;
    fixture.line.unavailableExpansion.reset();
    host.publishedScene(previous.state.support, settings);
    const auto fresh = host.snapshot();
    auto builder = fixture.builder().source(fixture.line, {1}, {2});
    auto request = agent({1}).resume(continuation, fresh, NavigationStopConnector{hold, 1});
    require(!fresh.owner && fresh.state == previous.state && fresh.version > previous.version,
            "a new world observation leaves the stopped body untouched");
    if (exerciseRefusals) {
        auto verify = [&](AgentPlanRequest input, NavigationIssue issue) {
            WorkBudget untouched(credits);
            const auto made = builder.open(input, {12, 2}, untouched, fixture.memory);
            require(!made.plan && made.problem.issue == issue && untouched.used() == 0,
                    "continuation refusal occurs before graph or connector work");
        };
        verify(agent({1}).resume({}, fresh), NavigationIssue::invalidInput);
        verify(agent({1}).resume(continuation, previous), NavigationIssue::stale);
        verify(agent({1}).resume(continuation, fresh), NavigationIssue::stale);
        auto outdated = fresh;
        outdated.version = previous.version;
        verify(agent({1}).resume(continuation, outdated, NavigationStopConnector{hold, 1}),
               NavigationIssue::stale);
        auto moved = fresh;
        moved.state.position.x += 1;
        verify(agent({1}).resume(continuation, moved, NavigationStopConnector{hold, 1}),
               NavigationIssue::stale);
        auto anotherGoal = request;
        verify(anotherGoal.goal(partial.stop), NavigationIssue::invalidInput);
        WorkBudget denied(0);
        const auto unavailable = builder.open(request, {12, 2}, denied, fixture.memory);
        require(!unavailable.plan && unavailable.problem.issue == NavigationIssue::workLimit,
                "no remaining work or grant is inherited");
        return;
    }
    auto next = builder.open(request, {12, 2}, nextWork, fixture.memory);
    require(next.plan && finishPlan(*next.plan).search.status == SearchStatus::found
                && !next.plan->report().partialRoute
                && next.plan->prepared()->request().initial == fresh.state
                && next.plan->prepared()->request().terminal == partial.originalGoal,
            "explicit resume plans from the observed stop to the original goal in known coverage");
    require(!next.plan->execution(firstOwner) && !host.snapshot().owner,
            "the previous authority cannot be reused and opening has no physical effects");
    require(next.plan->execution(execution, {100, 1}),
            "transfer the exact plan to the new authority");
    for (unsigned tick = 0; tick < 100 && !execution->arrival(); ++tick) {
        const auto proposed = execution->propose(host.observe({1}, physical), .125);
        require(bool(proposed.command), "resume uses ordinary execution commands");
        execution->acknowledge(host.submit(*proposed.command, physical));
    }
    require(execution->arrival() && !NavigationPartialContinuation::capture(*execution)
                && (execution->arrival()->state.position - partial.originalGoal.position).length()
                       <= values.execution.positionTolerance
                && !host.snapshot().owner,
            "only the exact continuation confirms physical arrival at the original goal");
}
void partialCoverage() {
    Fixture fixture;
    separateGoal(fixture);
    fixture.line.coverage = SearchSourceStatus::missingData;
    auto values = settings();
    values.partialRoute =
        NavigationPartialSettings{NavigationPartialMode::disconnected, partialHold(), 1, 0};
    for (const bool allowMissing : {false, true}) {
        WorkBudget work(credits);
        if (allowMissing)
            values.partialRoute->mode = NavigationPartialMode::missingData;
        fixture.config = resolved(values);
        auto built = fixture.build(work);
        require(bool(built.plan), "known endpoint with partly available geometry");
        const auto report = finishPlan(*built.plan);
        require(report.search.status == SearchStatus::missingData
                    && bool(report.partialRoute) == allowMissing
                    && report.phase
                           == (allowMissing ? NavigationPhase::ready : NavigationPhase::failed),
                "coverage and disconnection are independent opt-in causes");
        if (allowMissing)
            require(report.partialRoute->cause == SearchStatus::missingData
                        && report.partialRoute->stop == fixture.line.states[1],
                    "known prefix keeps the coverage cause and exact stop");
    }
}
void partialCoverageGap() {
    Fixture fixture;
    fixture.line.unavailableExpansion = SearchState{1};
    auto values = settings();
    values.partialRoute =
        NavigationPartialSettings{NavigationPartialMode::missingData, partialHold(), 1, 0};
    fixture.config = resolved(values);
    WorkBudget expansionWork(credits);
    auto expanded = fixture.build(expansionWork);
    require(bool(expanded.plan), "covered start and goal opened");
    const auto gap = finishPlan(*expanded.plan);
    require(gap.partialRoute && gap.search.incompleteCoverage
                && gap.partialRoute->cause == SearchStatus::missingData
                && gap.partialRoute->stop == fixture.line.states[1]
                && gap.partialRoute->originalGoal == fixture.line.states[2]
                && expanded.plan->prepared()->phases().size() == 2,
            "physical prefix uses the proven edge entering an unavailable expansion");
    expanded.plan.reset();
    ++fixture.line.version.revision;
    fixture.line.unavailableState = SearchState{2};
    WorkBudget missingWork(credits);
    auto missing = fixture.build(missingWork);
    require(bool(missing.plan), "borrowed source opens without a canonical goal");
    const auto goal = finishPlan(*missing.plan);
    require(goal.partialRoute && goal.partialRoute->originalGoal == fixture.line.states[2]
                && goal.partialRoute->stop == fixture.line.states[1],
            "an unavailable custom endpoint remains the original goal");
}
void partialVolumeCoverage() {
    using rgn_tests::box;
    enum class Coverage {
        outside,
        unknown,
        blocked
    };
    for (const auto mode : {Coverage::outside, Coverage::unknown, Coverage::blocked}) {
        rgn_tests::TrackingResource memory;
        rgn_tests::BoxVolumeGeometry geometry;
        if (mode == Coverage::unknown)
            geometry.missing.push_back(box({6, 0, 0}, {8, 8, 8}));
        if (mode == Coverage::blocked)
            geometry.solids.push_back(box({6, 0, 0}, {8, 8, 8}));
        rgn_tests::BoxWorld world;
        world.obstacles = geometry.solids;
        WorkBudget buildWork(credits);
        const auto volume =
            SparseVolumeBuilder().build(geometry,
                                        {box({0, 0, 0}, {8, 8, 8}), {}, geometry.revision()},
                                        VolumeSettings{3},
                                        {1 << 20, 1 << 20, 1024},
                                        buildWork,
                                        memory);
        require(bool(volume.volume), "covered fixture volume");
        auto values = settings();
        const auto hold = partialHold();
        values.partialRoute =
            NavigationPartialSettings{NavigationPartialMode::either, hold, 1, .25};
        const std::array durations{2.0};
        const std::array choices{MovementChoice{hold, 8.0, durations}};
        const std::array variants{VolumeMovementVariant{{}, 0}};
        const MovementState start{{1, 4, 4}, {}, {}, 0};
        const MovementState target{{mode == Coverage::outside ? 10.0 : 7.5, 4, 4}, {}, {}, 0};
        SearchRegistry searches;
        const auto build = [&](const NavigationSettings& config, WorkBudget& work) {
            return NavigationBuilder()
                .body({1}, world)
                .configuration(resolved(config))
                .search(searches)
                .volume(*volume.volume, variants, {1 << 20, 1 << 20, 128})
                .movements(choices)
                .build(start, target, {309, 1}, work, memory);
        };
        WorkBudget legacyWork(credits);
        auto strict = values;
        strict.partialRoute.reset();
        require(!build(strict, legacyWork).plan,
                "unavailable or blocked goal still fails ordinary opening");
        WorkBudget work(credits);
        auto built = build(values, work);
        require(bool(built.plan), "covered Volume opens with a goal outside free topology");
        const auto report = finishPlan(*built.plan);
        require(report.partialRoute && report.partialRoute->originalGoal == target
                    && report.partialRoute->cause
                           == (mode == Coverage::blocked ? SearchStatus::noPath
                                                         : SearchStatus::missingData)
                    && report.partialRoute->stop.position.x > start.position.x
                    && report.partialRoute->stop.position.x
                           < (mode == Coverage::outside ? 8.0 : 6.0)
                    && built.plan->prepared()->request().terminal == report.partialRoute->stop,
                "covered Volume stop preserves the goal and distinguishes blocked from uncovered");
    }
}
void partialRefusals() {
    Fixture fixture;
    separateGoal(fixture);
    auto values = settings();
    WorkBudget baseline(credits);
    auto disabled = fixture.build(baseline);
    require(disabled.plan && finishPlan(*disabled.plan).phase == NavigationPhase::failed
                && disabled.plan->report().search.status == SearchStatus::noPath
                && !disabled.plan->prepared(),
            "default retains all-or-nothing navigation");
    values.partialRoute =
        NavigationPartialSettings{NavigationPartialMode::either, partialHold(), 1, 0};
    fixture.config = resolved(values);
    fixture.world.hook =
        [&](const auto& candidate, auto&, auto&) -> std::optional<MovementBodyCheck> {
        if (candidate.request().initial == candidate.request().terminal)
            return fixture.world.answer(MovementStatus::refused, MovementRefusal::support);
        return {};
    };
    WorkBudget denied(credits);
    auto noHold = fixture.build(denied);
    require(noHold.plan && finishPlan(*noHold.plan).phase == NavigationPhase::failed
                && !noHold.plan->report().partialRoute && !noHold.plan->prepared(),
            "a reachable position without a host-validated hold is rejected");
    const auto stationary = values.partialRoute->hold;
    values.partialRoute->hold = std::make_shared<ExcursionHold>();
    fixture.config = resolved(values);
    bool intervalValidated = false;
    fixture.world.hook = [&](const auto& candidate,
                             auto& trajectory,
                             auto& context) -> std::optional<MovementBodyCheck> {
        if (candidate.modelRevision() != values.partialRoute->hold->revision())
            return {};
        const auto check = fixture.world.validateBody(candidate, trajectory, context);
        intervalValidated = check.status == MovementStatus::ready;
        return check;
    };
    WorkBudget moving(credits);
    auto excursion = fixture.build(moving);
    require(excursion.plan && finishPlan(*excursion.plan).phase == NavigationPhase::failed
                && intervalValidated && !excursion.plan->report().partialRoute
                && !excursion.plan->prepared(),
            "identical stationary endpoints do not certify a stationary interval");
    values.partialRoute->hold = stationary;
    fixture.config = resolved(values);
    fixture.world.hook = {};
    WorkBudget shortGrant(baseline.used());
    auto insufficient = fixture.build(shortGrant);
    require(insufficient.plan
                && finishPlan(*insufficient.plan).problem.issue == NavigationIssue::workLimit
                && !insufficient.plan->prepared(),
            "partial preparation has no hidden work grant");
    WorkBudget editing(credits);
    auto stale = fixture.build(editing);
    require(stale.plan && finishPlan(*stale.plan).partialRoute, "prepare before world changes");
    ++fixture.world.version.revision;
    require(!stale.plan->execution({330, 1})
                && stale.plan->report().problem.issue == NavigationIssue::stale,
            "a stale partial trajectory yields no movement authority");
}
void partialConfiguration() {
    auto common = settings();
    WorkBudget work(credits);
    Fixture fixture;
    auto input = NavigationConfigurationBuilder()
                     .common(common, {40, 1})
                     .requestPolicy({})
                     .capture({256, 8, 8, 8, 8, 8192}, work, fixture.memory);
    require(bool(input.input), "capture common partial settings");
    NavigationProfileBuilder profile(
        std::move(*input.input), {41, 1}, {42, 1}, {256, 8, 8192}, work, fixture.memory);
    profile.routing().partialRoute({NavigationPartialMode::either, partialHold(), 1, 0});
    auto built = profile.build({256, {}}, work, fixture.memory);
    require(built.profile && built.profile->configuration.values().partialRoute
                && built.profile->configuration.origins().partialRoute
                       == ConfigurationOrigin::profile,
            "C++ routing chain selects and owns partial configuration");
    NavigationOverrides request;
    request.partialRoute = NavigationPartialSettings{};
    common.partialRoute = built.profile->configuration.values().partialRoute;
    NavigationOverridePolicy policy{};
    auto resolve = [&] {
        return NavigationConfigurationBuilder()
            .common(common, {40, 1})
            .request(request, {43, 1})
            .requestPolicy(policy)
            .resolve({44, 1}, 256);
    };
    require(resolve().status == ConfigurationStatus::forbiddenOverride,
            "request override needs explicit authority");
    policy.partialRoute = true;
    auto disabled = resolve();
    require(disabled.configuration
                && disabled.configuration->values().partialRoute->mode
                       == NavigationPartialMode::disabled,
            "an authorized request can opt out of inherited configuration");
    request.partialRoute->holdDuration = -1;
    require(resolve().status == ConfigurationStatus::invalidSettings,
            "invalid hold interval is refused without publishing configuration");
}
void profile(unsigned count) {
    require(count > 0, "positive independent trials");
    std::uint64_t nav{}, physics{}, steps{};
    for (unsigned i = 0; i < count; ++i)
        for (auto run : {ground, volume}) {
            const auto c = run();
            nav += c.navigation;
            physics += c.physics;
            steps += c.steps;
        }
    std::printf("navigation profile pairs=%u navigation=%llu physics=%llu steps=%llu\n",
                count,
                static_cast<unsigned long long>(nav),
                static_cast<unsigned long long>(physics),
                static_cast<unsigned long long>(steps));
}
}
int main(int argc, char** argv) {
    try {
        require(argc >= 2, "navigation category");
        const std::string_view category = argv[1];
        if (category == "profile") {
            require(argc == 3, "profile repetitions");
            unsigned count{};
            const std::string_view text = argv[2];
            const auto parsed = std::from_chars(text.data(), text.data() + text.size(), count);
            require(parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size(),
                    "profile count syntax");
            profile(count);
            return 0;
        }
        if (category == "profile-corridor" || category == "profile-partial") {
            require(argc == 5, "profile mode size repetitions");
            const auto count = [](std::string_view text) {
                unsigned value{};
                const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
                require(parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size(),
                        "profile count syntax");
                return value;
            };
            if (category == "profile-partial")
                profilePartial(argv[2], count(argv[3]), count(argv[4]));
            else
                profileCorridor(argv[2], count(argv[3]), count(argv[4]));
            return 0;
        }
        require(argc == 2, "one category");
        if (category == "configuration")
            configuration();
        else if (category == "configuration-incremental-resolution")
            incrementalConfigurationResolution();
        else if (category == "configuration-incremental-permissions")
            incrementalConfigurationPermissions();
        else if (category == "configuration-incremental-snapshot")
            incrementalConfigurationSnapshot();
        else if (category == "selection")
            selection();
        else if (category == "journeys")
            journeys();
        else if (category == "theta-volume" || category == "lazy-theta-volume") {
            static_cast<void>(volumeCase({},
                                         false,
                                         searchAlgorithms::aStar,
                                         JourneyGoal::fixed,
                                         VolumeComparison::smoothed));
            static_cast<void>(volumeCase({},
                                         false,
                                         searchAlgorithms::thetaStar,
                                         JourneyGoal::fixed,
                                         VolumeComparison::direct));
            if (category == "lazy-theta-volume")
                static_cast<void>(volumeCase({},
                                             false,
                                             searchAlgorithms::lazyThetaStar,
                                             JourneyGoal::fixed,
                                             VolumeComparison::direct));
        } else if (category == "random-point-journeys")
            randomPointJourneys();
        else if (category == "waypoint-order")
            waypointOrder();
        else if (category == "waypoint-receipts")
            waypointReceipts();
        else if (category == "waypoint-ground")
            waypointGround();
        else if (category == "waypoint-volume")
            waypointVolume();
        else if (category == "validity")
            validity();
        else if (category == "route-modes")
            corridorModes();
        else if (category == "route-custom")
            corridorCustom();
        else if (category == "route-refusals")
            corridorRefusals();
        else if (category == "route-smoothing")
            corridorSmoothing();
        else if (category == "route-incremental")
            corridorIncremental();
        else if (category == "partial-preparation")
            partialPreparation();
        else if (category == "partial-resume" || category == "partial-resume-refusals")
            partialResume(category == "partial-resume-refusals");
        else if (category == "partial-coverage")
            partialCoverage();
        else if (category == "partial-coverage-gap")
            partialCoverageGap();
        else if (category == "partial-volume-coverage")
            partialVolumeCoverage();
        else if (category == "partial-refusals")
            partialRefusals();
        else if (category == "partial-configuration")
            partialConfiguration();
        else if (category == "resources")
            resources();
        else if (category == "repaired-preparation")
            repairedPreparation();
        else if (category == "snapshot-admission")
            snapshotAdmission();
        else if (category == "snapshot-interruption")
            snapshotInterruption();
        else if (category == "snapshot-receipts")
            snapshotReceipts();
        else if (category == "snapshot-isolation")
            snapshotIsolation();
        else if (category == "snapshot-lifetime")
            snapshotLifetime();
        else
            throw std::runtime_error("unknown category");
        std::printf("navigation %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "navigation: %s\n", error.what());
        return 1;
    }
}
