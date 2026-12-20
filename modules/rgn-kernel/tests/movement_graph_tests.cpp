// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/movement_graph.h>
#include <rgn/planning/destination_ranking.h>
#include <rgn/motion/steering_field.h>
#include <rgn/planning/incremental_search.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/volume_movement.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/movement/movement_catalogue.h>
#include "../src/navigation/path_preparation.h"
#include "support/box_world.h"
#include "support/tracking_resource.h"
#include "simulation/force_host.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <limits>
#include <map>
#include <tuple>
#include <vector>

namespace {
using namespace rgn;
using Memory = rgn_tests::TrackingResource;
using namespace rgn::studio::simulation;
constexpr std::uint64_t credits = 100000000;
const MovementChecks checks{1 << 20, 1e-7, 1e-7};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
NavigationSettings settings() {
    return {std::string(searchAlgorithms::aStar),
            {1024, 1024, 1 << 22},
            checks,
            {1024, 1 << 22, 1 << 20},
            {1e-6, 1e-6, 1e-6, .125, 1 << 16},
            1 << 20};
}
struct Sampler final : GroundStateSampler {
    SourceRevision version{10, 1};
    SourceRevision revision() const noexcept override {
        return version;
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext&) override {
        const auto point = mesh.frame().toWorld(local);
        if (!point)
            return SearchSourceStatus::numericRange;
        return sink.offer({*point, {}, MovementSupport{1}, 0}) ? SearchSourceStatus::ready
                                                               : SearchSourceStatus::invalid;
    }
};
std::shared_ptr<const MovementModel> model(bool flight) {
    auto builder = MovementBuilder()
                       .kinematics({100, 100, 100, 10},
                                   flight ? MovementMetric::spatial : MovementMetric::gravityPlane)
                       .objective({1, 0, 0})
                       .contacts(flight ? MovementContact::endpointSupport
                                        : MovementContact::continuousSupport,
                                 flight ? EndpointSupport::forbidden : EndpointSupport::required)
                       .velocityTransfer({})
                       .controlAcceleration(100);
    auto result = builder.build({20, flight ? 2U : 1U});
    require(bool(result.model), "fixture declarative model");
    return result.model;
}
struct GroundFixture {
    Memory memory;
    Sampler sampler;
    std::unique_ptr<GroundMesh> mesh;
    std::shared_ptr<GroundMovementSource> source;
    const MovementState initial{{1, 0, 1}, {}, MovementSupport{1}, 0},
        terminal{{7, 0, 1}, {}, MovementSupport{1}, 0};
    std::vector<SearchState> ids;
    GroundFixture() {
        const std::array<Triangle, 2> floor{
            {{{0, 0, 0}, {0, 0, 8}, {8, 0, 8}}, {{0, 0, 0}, {8, 0, 8}, {8, 0, 0}}}};
        WorkBudget work(credits);
        auto built = RecastGroundBuilder().build({floor,
                                                  {{}, GroundUpAxis::positiveY},
                                                  *Aabb::fromCorners({-1, -1, -1}, {9, 3, 9}),
                                                  {21, 1}},
                                                 {.5, .25, 1, .2, .5, 45, 1.3F, 12, 0, 0, 6, .0001},
                                                 {1 << 22, 1 << 20, 1024},
                                                 work,
                                                 memory);
        require(bool(built.mesh), "native Ground mesh");
        mesh = std::move(built.mesh);
        const std::array<double, 2> times{2, 3};
        const std::array<MovementChoice, 1> choices{{{model(false), 100, times}}};
        const std::array anchors{initial, terminal};
        auto generated = buildGroundMovementSource(
            *mesh, sampler, choices, {1}, {8, 1}, {128, 1 << 20}, {22, 1}, work, memory, anchors);
        require(bool(generated.source), "native Ground proposals");
        source = std::move(generated.source);
        for (std::size_t i = 0; i < source->states().size(); ++i)
            ids.push_back({i});
    }
};
// Conservative coarse classification, resolved into free leaves at unequal
// levels. No solids; native SparseVolumeBuilder still owns the actual tree.
struct RefinedEmpty final : VolumeGeometry {
    SourceRevision revision() const noexcept override {
        return {30, 1};
    }
    VolumeCheck classify(const Aabb& box, WorkContext&) override {
        const auto width = box.maximum().x - box.minimum().x;
        return {VolumeStatus::ready,
                width > 4 || (box.minimum().x >= 4 && width > 2) ? VolumeRegion::mixed
                                                                 : VolumeRegion::free};
    }
};
struct OpaqueVolume final : Volume {
    const Volume& base;
    std::uint32_t mask;
    bool variableOrder{true};
    mutable bool reverse{};
    std::optional<Vec3> missingPoint;
    OpaqueVolume(const Volume& base, std::uint32_t mask) : base(base), mask(mask) {}
    SourceRevision revision() const noexcept override {
        return base.revision();
    }
    Aabb bounds() const noexcept override {
        return base.bounds();
    }
    Vec3 origin() const noexcept override {
        return base.origin();
    }
    VolumeSettings settings() const noexcept override {
        return base.settings();
    }
    bool fullyKnown() const noexcept override {
        return base.fullyKnown();
    }
    const VolumeBuildStatistics& statistics() const noexcept override {
        return base.statistics();
    }
    VolumeCellResult mapped(VolumeCellResult result) const {
        if (result.cell)
            result.cell->id.value ^= mask;
        return result;
    }
    VolumeCellResult locate(Vec3 p, WorkContext& c) const override {
        if (missingPoint == p)
            return {VolumeStatus::missingData, {}, {}};
        return mapped(base.locate(p, c));
    }
    VolumeCellResult cell(VolumeCellId id, std::size_t bytes, WorkContext& c) const override {
        return mapped(base.cell({id.value ^ mask}, bytes, c));
    }
    VolumeRegionResult classify(const Aabb& box, std::size_t bytes, WorkContext& c) const override {
        return base.classify(box, bytes, c);
    }
    VolumeVisitResult
    visit(const Aabb& box, VolumeCellSink& sink, std::size_t bytes, WorkContext& c) const override {
        struct Collect final : VolumeCellSink {
            std::vector<VolumeCell> values;
            bool offer(const VolumeCell& cell) override {
                values.push_back(cell);
                return true;
            }
        } collected;
        auto result = base.visit(box, collected, bytes, c);
        if (result.status != VolumeStatus::ready)
            return result;
        if (variableOrder) {
            reverse = !reverse;
            if (reverse)
                std::reverse(collected.values.begin(), collected.values.end());
        }
        for (auto item : collected.values) {
            item.id.value ^= mask;
            if (!sink.offer(item)) {
                result.status = VolumeStatus::stopped;
                break;
            }
        }
        return result;
    }
};
struct VolumeFixture {
    Memory memory;
    RefinedEmpty geometry;
    std::unique_ptr<Volume> volume;
    std::unique_ptr<OpaqueVolume> opaque;
    std::shared_ptr<MovementSource> source;
    std::vector<SearchState> ids;
    const MovementState initial{{1, 2, 2}, {}, {}, 0}, terminal{{7, 2, 2}, {}, {}, 0};
    explicit VolumeFixture(std::uint32_t mask = 0,
                           std::span<const VolumeMovementVariant> declared = {},
                           std::span<const double> horizons = {}) {
        WorkBudget work(credits);
        auto built =
            SparseVolumeBuilder().build(geometry,
                                        {*Aabb::fromCorners({0, 0, 0}, {8, 8, 8}), {}, {31, 1}},
                                        VolumeSettings(2),
                                        {1 << 20, 1 << 22, 1024},
                                        work,
                                        memory);
        require(bool(built.volume), "native sparse Volume");
        volume = std::move(built.volume);
        opaque = std::make_unique<OpaqueVolume>(*volume, mask);
        const std::array<VolumeMovementVariant, 2> defaults{{{{}, 0}, {{.25, 0, 0}, 0}}};
        const auto variants =
            declared.empty() ? std::span<const VolumeMovementVariant>(defaults) : declared;
        const std::array<double, 1> defaultHorizon{100};
        if (horizons.empty())
            horizons = defaultHorizon;
        const std::array<double, 2> times{2, 3};
        std::vector<MovementChoice> choices;
        const auto profile = model(true);
        for (const auto horizon : horizons)
            choices.push_back({profile, horizon, times});
        auto generated = buildVolumeMovementSource(*opaque,
                                                   initial,
                                                   terminal,
                                                   variants,
                                                   choices,
                                                   {1},
                                                   {1 << 20, 1 << 20, 1024},
                                                   {32, 1},
                                                   work,
                                                   memory);
        require(bool(generated.source), "native Volume proposals");
        source = std::move(generated.source);
        ids = {{0}, {1}};
        struct Collect final : VolumeCellSink {
            std::vector<SearchState>& ids;
            std::uint64_t variants;
            Collect(std::vector<SearchState>& ids, std::uint64_t variants)
                : ids(ids), variants(variants) {}
            bool offer(const VolumeCell& cell) override {
                if (cell.region == VolumeRegion::free)
                    for (std::uint64_t v = 0; v < variants; ++v)
                        ids.push_back({2 + std::uint64_t(cell.id.value) * variants + v});
                return true;
            }
        } collected{ids, variants.size()};
        WorkContext context{work, memory};
        require(opaque->visit(opaque->bounds(), collected, 1 << 20, context).status
                    == VolumeStatus::ready,
                "fixture canonical Volume IDs");
    }
};
struct Proposals final : MovementTransitionSink {
    std::vector<MovementTransition> values;
    bool offer(const MovementTransition& item) override {
        values.push_back(item);
        return true;
    }
};
struct Arcs final : SearchArcSink {
    std::vector<SearchArc> values;
    bool offer(const SearchArc& item) override {
        values.push_back(item);
        return true;
    }
};
using Key = std::tuple<std::uint64_t, std::uint64_t, std::uint64_t>;
Key key(const MovementTransition& e) {
    return {e.from.value, e.target.value, e.action.value};
}
Key key(const SearchArc& e) {
    return {e.from.value, e.target.value, e.action.value};
}
void incidence(MovementSource& source, std::span<const SearchState> ids, Memory& memory) {
    WorkBudget work(credits);
    WorkContext context{work, memory};
    std::map<Key, MovementTransition> expected;
    const auto resident = memory.live;
    for (auto id : ids) {
        require(source.presence(id, context).present, "native presence of canonical ID");
        Proposals out;
        require(source.expand(id, out, context) == SearchSourceStatus::ready,
                "complete native outgoing");
        for (const auto& e : out.values)
            require(expected.emplace(key(e), e).second, "unique outgoing semantic action");
    }
    std::map<Key, MovementTransition> actual;
    for (auto id : ids) {
        Proposals incoming;
        require(source.incoming(id, incoming, context) == SearchSourceStatus::ready,
                "complete native incoming");
        for (const auto& e : incoming.values) {
            require(e.target == id && actual.emplace(key(e), e).second,
                    "incoming target and uniqueness");
            const auto old = expected.find(key(e));
            require(old != expected.end() && e.model == old->second.model
                        && e.request.initial == old->second.request.initial
                        && e.request.terminal == old->second.request.terminal
                        && e.request.duration == old->second.request.duration,
                    "original orientation/model/duration preserved");
            const auto decoded = source.describe(e.action, context);
            require(decoded.transition && key(*decoded.transition) == key(e),
                    "incoming action reproduces via original describe");
        }
    }
    require(actual.size() == expected.size() && !actual.empty(),
            "all and only forward proposals appear in reverse incidence");
    require(memory.live == resident, "no retained inverse matrix/cache");
    std::printf("native incidence states=%zu proposals=%zu work=%llu retained=%zu peak=%zu\n",
                ids.size(),
                actual.size(),
                static_cast<unsigned long long>(work.used()),
                resident,
                memory.peak);
}
std::shared_ptr<rgn_tests::BoxWorld> world(std::uint64_t epoch, bool blocked) {
    auto result = std::make_shared<rgn_tests::BoxWorld>();
    result->version = {7, epoch};
    result->shape = BodyBoxes({.1, .1, .1});
    if (blocked)
        result->obstacles.push_back(*Aabb::fromCorners({3, -1, -1}, {5, 9, 9}));
    return result;
}
void ground() {
    GroundFixture fixture;
    incidence(*fixture.source, fixture.ids, fixture.memory);
    WorkBudget work(100);
    WorkContext context{work, fixture.memory};
    require(!fixture.source->presence({UINT64_MAX}, context).present, "absent Ground ID");
}
void volume() {
    for (auto mask : {0U, 0x40000000U}) {
        VolumeFixture fixture(mask);
        incidence(*fixture.source, fixture.ids, fixture.memory);
        WorkBudget work(credits);
        WorkContext context{work, fixture.memory};
        Proposals empty;
        require(fixture.source->incoming({0}, empty, context) == SearchSourceStatus::ready
                    && empty.values.empty(),
                "initial anchor has no predecessors");
        require(fixture.source->expand({1}, empty, context) == SearchSourceStatus::ready
                    && empty.values.empty(),
                "terminal anchor has no successors");
        if (mask)
            require(fixture.source->presence({2}, context).status == SearchSourceStatus::invalid,
                    "opaque resolution failure is not silently absence");
    }
    const std::array<VolumeMovementVariant, 4> variants{
        {{{}, 0}, {{.25, 0, 0}, 1}, {{0, .5, 0}, 2}, {{0, 0, -.5}, 42}}};
    const std::array<double, 3> horizons{0, 2, 100};
    for (const auto count : {1U, 4U}) {
        VolumeFixture varied(0x40000000U, std::span(variants).first(count), horizons);
        incidence(*varied.source, varied.ids, varied.memory);
    }
}
struct Contacts final : GroundContacts {
    bool flight;
    explicit Contacts(bool flight) : flight(flight) {}
    double plane() const noexcept override {
        return flight ? -100 : 0;
    }
    std::optional<MovementSupport> contact(Vec3, Vec3) const override {
        return flight ? std::nullopt : std::optional(MovementSupport{1});
    }
    bool covers(const Aabb&) const override {
        return !flight;
    }
};
template <class Fixture>
void repaired(Fixture& fixture, bool flight) {
    auto liveWorld = world(1, false);
    auto view = std::make_shared<MovementSearchGraph>(
        fixture.source, liveWorld, checks, SourceRevision{40, 1});
    auto grant = std::make_unique<WorkBudget>(credits);
    IncrementalSearchRegistry registry;
    auto created = registry.create(searchAlgorithms::lpaStar,
                                   view,
                                   {{0}, {1}, {41, 1}},
                                   {1024, 1024, 1 << 23, 1 << 22, 1024},
                                   *grant,
                                   fixture.memory);
    require(bool(created.session), "native physical graph LPA* session");
    const auto finish = [&] {
        for (unsigned i = 0; i < 10000; ++i) {
            const auto report = created.session->advance(4);
            if (report.search.status != SearchStatus::inProgress)
                return report;
        }
        throw std::runtime_error("native physical repair did not finish");
    };
    const auto verify = [&](SearchStatus expected) {
        const auto report = finish();
        if (report.search.status != expected)
            std::fprintf(stderr,
                         "native repair status=%d expected=%d work=%llu\n",
                         int(report.search.status),
                         int(expected),
                         static_cast<unsigned long long>(grant->used()));
        require(report.search.status == expected, "native physical repair outcome");
        WorkBudget staticWork(credits);
        MovementSearchSpace stat(*fixture.source, *liveWorld, {1}, checks, report.search.revision);
        SearchRegistry ordinary;
        auto fresh = ordinary.create(searchAlgorithms::dijkstra,
                                     stat,
                                     {0},
                                     staticWork,
                                     {1024, 4096, 1 << 23},
                                     fixture.memory);
        require(bool(fresh.query), "fresh static oracle");
        SearchReport oracle;
        do {
            oracle = fresh.query->advance(64);
        } while (oracle.status == SearchStatus::inProgress);
        require(oracle.status == report.search.status
                    && (expected != SearchStatus::found || oracle.cost == report.search.cost),
                "repair agrees with fresh Dijkstra physical graph");
        return report;
    };
    verify(SearchStatus::found);
    for (bool blocked : {true, false}) {
        auto nextWorld = world(view->revision().revision + 1, blocked);
        auto next = std::make_shared<MovementSearchGraph>(
            fixture.source, nextWorld, checks, SourceRevision{40, nextWorld->version.revision});
        WorkBudget producer(credits);
        auto changes =
            SearchChangeSetBuilder()
                .states(fixture.ids)
                .build(
                    view->revision(), next->revision(), {1024, 1 << 20}, producer, fixture.memory);
        require(bool(changes.changes), "complete native-source world change set");
        auto nextGrant = std::make_unique<WorkBudget>(credits);
        require(created.session
                    ->update(next,
                             *changes.changes,
                             {{0}, {1}, {41, nextWorld->version.revision}},
                             *nextGrant)
                    .accepted(),
                "explicit native view replacement");
        grant = std::move(nextGrant);
        view = next;
        liveWorld = nextWorld;
        verify(blocked ? SearchStatus::noPath : SearchStatus::found);
    }
    const auto report = created.session->report();
    std::vector<SearchPathStep> path(report.search.pathSize);
    require(created.session->copyPath(path) == SearchCopyStatus::copied, "native repaired path");
    auto prepared = navigation_detail::preparePath(
        path,
        navigation_detail::completePath(report.search),
        {0},
        {1},
        *view,
        *liveWorld,
        MovementSequenceRequest{fixture.initial, fixture.terminal, {1}},
        report.search.revision,
        settings(),
        *grant,
        fixture.memory,
        [&] {
            navigation_detail::require(!grant->exhausted(), NavigationIssue::workLimit);
            navigation_detail::require(view->revision() == report.graph, NavigationIssue::stale);
        });
    require(bool(prepared.sequence), "native repaired actions use common physical assembler");
    Contacts contacts(flight);
    ForceHost host(*liveWorld,
                   contacts,
                   {1},
                   fixture.initial,
                   {2,
                    1000,
                    20,
                    20,
                    1e-7,
                    1e-7,
                    1e-7,
                    1 << 16,
                    flight ? ForceConstraint::freeSpace : ForceConstraint::support,
                    1e-7});
    MovementExecution execution(std::move(prepared.sequence),
                                *liveWorld,
                                nullptr,
                                settings().execution,
                                checks,
                                {42, 1},
                                *grant,
                                fixture.memory);
    WorkBudget physics(credits);
    WorkContext context{physics, fixture.memory};
    for (unsigned tick = 0; tick < 10000 && execution.report().phase != ExecutionPhase::completed;
         ++tick) {
        auto proposed = execution.propose(host.observe({1}, context), .125);
        require(bool(proposed.command), "repaired execution command");
        const auto receipt = host.submit(*proposed.command, context);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "repaired command physically applied");
        execution.acknowledge(receipt);
    }
    require(execution.report().phase == ExecutionPhase::completed && !host.snapshot().owner
                && (host.snapshot().state.position - fixture.terminal.position).length() <= 1e-6,
            "repaired native route reaches observed destination");
    std::printf(
        "native repaired %s states=%zu episode=%llu work=%llu physics_steps=%llu peak_bytes=%zu cost=%a path=",
        flight ? "Volume" : "Ground",
        fixture.ids.size(),
        static_cast<unsigned long long>(report.episode),
        static_cast<unsigned long long>(grant->used()),
        static_cast<unsigned long long>(host.physicsSteps),
        fixture.memory.peak,
        report.search.cost);
    for (const auto& step : path) {
        std::printf("%llu/", static_cast<unsigned long long>(step.state.value));
        if (step.action)
            std::printf("%llu", static_cast<unsigned long long>(step.action->value));
        else
            std::printf("root");
        std::printf("/%a;", step.cost);
    }
    std::puts("");
}
void repair() {
    GroundFixture ground;
    repaired(ground, false);
    VolumeFixture volume;
    repaired(volume, true);
}
void resources() {
    VolumeFixture fixture;
    fixture.opaque->variableOrder = false;
    auto host = world(1, false);
    MovementSearchGraph graph(fixture.source, host, checks, {50, 1});
    WorkBudget setup(credits);
    WorkContext warmed{setup, fixture.memory};
    require(graph.presence({1}, warmed).present, "explicit setup of immutable anchor proofs");
    const auto initial = fixture.memory.live;
    WorkBudget reference(credits);
    WorkContext base{reference, fixture.memory};
    Arcs edges;
    require(graph.arcs({1}, SearchAdjacency::incoming, edges, base) == SearchSourceStatus::ready
                && !edges.values.empty(),
            "incoming resource baseline");
    const auto used = reference.used();
    for (std::uint64_t limit = 0; limit < used; ++limit) {
        WorkBudget cut(limit);
        WorkContext context{cut, fixture.memory};
        Arcs output;
        require(graph.arcs({1}, SearchAdjacency::incoming, output, context)
                        == SearchSourceStatus::workLimit
                    && cut.used() <= limit,
                "every incoming work prefix refuses completion");
        require(fixture.memory.live == initial,
                "work refusal releases all transient incidence/physics buffers");
    }
    fixture.memory.refuse = true;
    WorkBudget generous(credits);
    WorkContext context{generous, fixture.memory};
    Arcs output;
    require(graph.arcs({1}, SearchAdjacency::incoming, output, context)
                == SearchSourceStatus::allocationFailure,
            "incoming allocation failure visible");
    fixture.memory.refuse = false;
    require(fixture.memory.live == initial, "allocation failure releases temporary buffers");
    require(graph.arcs({1}, SearchAdjacency::incoming, output, context)
                == SearchSourceStatus::ready,
            "another explicit caller is not contaminated by a failed grant");
    struct Stop final : MovementTransitionSink {
        unsigned calls{};
        bool offer(const MovementTransition&) override {
            ++calls;
            return false;
        }
    } stopped;
    require(fixture.source->incoming({1}, stopped, context) != SearchSourceStatus::ready
                && stopped.calls == 1,
            "incoming stops immediately after downstream false");
    std::printf("native incoming work prefixes=%llu graph_control=%zu\n",
                static_cast<unsigned long long>(used),
                sizeof(MovementSearchGraph));
}
void validity() {
    GroundFixture fixture;
    auto host = world(1, false);
    auto graph =
        std::make_shared<MovementSearchGraph>(fixture.source, host, checks, SourceRevision{60, 1});
    WorkBudget work(credits);
    WorkContext context{work, fixture.memory};
    Arcs output;
    ++host->version.revision;
    require(graph->arcs({0}, SearchAdjacency::outgoing, output, context)
                == SearchSourceStatus::stale,
            "captured world mutation invalidates native view");
    auto fresh =
        std::make_shared<MovementSearchGraph>(fixture.source, host, checks, SourceRevision{60, 2});
    host->hook = [&](auto&, auto&, auto& c) -> std::optional<MovementBodyCheck> {
        static_cast<void>(fresh->presence({0}, c));
        return {};
    };
    require(fresh->arcs({0}, SearchAdjacency::outgoing, output, context)
                == SearchSourceStatus::invalid,
            "ignored graph reentrance latched");
    host->hook = {};
    MovementSearchGraph empty({}, host, checks, {61, 1});
    require(empty.presence({0}, context).status == SearchSourceStatus::invalid,
            "null source explicit invalid");
    struct StaticOnly final : MovementSource {
        mutable unsigned revisions{};
        SourceRevision revision() const noexcept override {
            ++revisions;
            return {62, 1};
        }
        MovementNodeResult state(SearchState, WorkContext&) override {
            return {SearchSourceStatus::ready, MovementState{}};
        }
        SearchSourceStatus expand(SearchState, MovementTransitionSink&, WorkContext&) override {
            return SearchSourceStatus::ready;
        }
        MovementLookup describe(SearchAction, WorkContext&) override {
            return {SearchSourceStatus::invalid, {}};
        }
    };
    MovementSearchGraph unsupported(std::make_shared<StaticOnly>(), host, checks, {63, 1});
    require(unsupported.presence({0}, context).status == SearchSourceStatus::unsupported,
            "static-only source never pretends to be revisable");
    auto invalidChecks = checks;
    invalidChecks.positionTolerance = std::numeric_limits<double>::quiet_NaN();
    auto counted = std::make_shared<StaticOnly>();
    MovementSearchGraph malformed(counted, host, invalidChecks, {64, 1});
    require(malformed.estimate({0}, {1}, context).status == SearchSourceStatus::invalid
                && counted->revisions == 0,
            "invalid checks touch no source metadata and are not a successful zero-bound fallback");
    std::weak_ptr<MovementSource> sourceOwner = fixture.source;
    std::weak_ptr<MovementWorld> worldOwner = host;
    fixture.source.reset();
    host.reset();
    require(!sourceOwner.expired() && !worldOwner.expired(),
            "graph owns source/world across caller release");
}
}
namespace {
template <class Fixture>
void nativeField(Fixture& fixture) {
    auto host = world(1, false);
    const SourceRevision revision{76, 1};
    const MovementSearchGraph graph(fixture.source, host, checks, revision);
    WorkBudget buildWork(credits);
    const auto built =
        buildDestinationField(graph, {1}, {1024, 1024, 1 << 22}, buildWork, fixture.memory);
    require(built.field && built.field->size() > 1, "native physical reverse field");
    const auto secondHandle = *built.field;
    WorkBudget readWork(credits);
    WorkContext context{readWork, fixture.memory};
    const auto step = built.field->lookup({0}, revision, readWork);
    require(step.step.has_value(), "the original anchor can reach the destination");
    const auto original = graph.describe(step.step->action, context);
    require(original.transition.has_value(), "the field action can be described by its owner");
    const auto direction = (original.transition->request.terminal.position
                            - original.transition->request.initial.position)
                               .unit();
    require(direction.has_value(), "the chosen physical action translates");
    const auto expected = *direction * .75;
    for (const auto body : {MovementBody{1}, MovementBody{2}}) {
        auto state = fixture.initial;
        state.position.x += body.value == 1 ? 0 : .125;
        const MovementObservation observed{body, host->version, 1, 2, state, {}};
        const SteeringFieldObservation current{observed, {{{77, 1}, 2}, revision}};
        const auto result =
            followFlowField(secondHandle, graph, {current, {0}}, current, .75, context);
        require(result.drive
                    && std::get<SteeringVelocityTarget>(result.drive->target).velocity == expected,
                "compatible observed bodies use the same original displacement");
        const MovementObservation arrived{body, host->version, 2, 3, fixture.terminal, {}};
        const SteeringFieldObservation atRoot{arrived, {{{77, 1}, 3}, revision}};
        const auto root = followFlowField(secondHandle, graph, {atRoot, {1}}, atRoot, .75, context);
        require(root.drive
                    && std::get<SteeringVelocityTarget>(root.drive->target).velocity == Vec3{},
                "the root is a real zero vector");
    }
    const MovementObservation observed{{1}, host->version, 1, 2, fixture.initial, {}};
    const SteeringFieldObservation current{observed, {{{77, 1}, 2}, revision}};
    ++host->version.revision;
    const auto stale = followFlowField(secondHandle, graph, {current, {0}}, current, .75, context);
    require(stale.status == SteeringStatus::staleTarget && !stale.drive,
            "a changed physical world revokes the field");
    std::printf("destination field states=%zu work=%llu resident=%zu peak=%zu\n",
                built.statistics.states,
                static_cast<unsigned long long>(built.statistics.work),
                built.statistics.residentBytes,
                built.statistics.peakBytes);
}
void flowField() {
    GroundFixture ground;
    nativeField(ground);
    VolumeFixture volume;
    nativeField(volume);
}

template <class Fixture>
void nativeRanking(Fixture& fixture) {
    const SourceRevision revision{78, 1};
    const SearchLimits caps{1024, 1024, 1 << 22};
    const auto preference = MovementRoutePreference{MovementRouteMode::fastest};
    auto host = world(1, false);
    const MovementSearchGraph graph(fixture.source, host, checks, revision, preference);
    const std::array candidates{DestinationCandidate{20, {1}, true, 0},
                                DestinationCandidate{30, fixture.ids.at(2), true, 0},
                                DestinationCandidate{10, {0}, true, 0}};
    std::array<DestinationRank, candidates.size()> ranked{};
    WorkBudget work(credits);
    const auto before = fixture.memory.live;
    const auto report =
        rankDestinations(graph, revision, {0}, candidates, ranked, caps, work, fixture.memory);
    require(report.status == SearchStatus::found && fixture.memory.live == before,
            "physical ranking publishes no retained graph workspace");

    SearchRegistry search;
    WorkBudget separate(credits);
    std::uint64_t separateExpansions{};
    std::size_t separatePeak{};
    for (const auto& rank : ranked) {
        MovementSearchSpace single(
            *fixture.source, *host, rank.candidate.state, checks, revision, preference);
        auto query =
            search.create(searchAlgorithms::dijkstra, single, {0}, separate, caps, fixture.memory);
        require(bool(query.query), "physical independent search is available");
        const auto result = query.query->advance(std::numeric_limits<std::uint64_t>::max());
        const bool reachable = rank.eligibility == DestinationEligibility::reachable;
        require((reachable ? result.status == SearchStatus::found
                           : result.status == SearchStatus::noPath)
                    && rank.costs.has_value() == reachable
                    && (!reachable || result.cost == rank.costs->route),
                "shared physical route cost agrees with independent searches");
        separateExpansions += result.statistics.expansions;
        separatePeak = std::max(separatePeak, result.statistics.peakBytes);
    }
    std::printf(
        "destination ranking expansions=%llu/%llu work=%llu/%llu peak=%zu/%zu (shared/independent)\n",
        static_cast<unsigned long long>(report.traversal.expansions),
        static_cast<unsigned long long>(separateExpansions),
        static_cast<unsigned long long>(report.work),
        static_cast<unsigned long long>(separate.used()),
        report.peakBytes,
        separatePeak);
    require(ranked[0].candidate.id == 10 && ranked[0].costs && ranked[0].costs->route == 0
                && std::any_of(ranked.begin(),
                               ranked.end(),
                               [](const auto& item) {
                                   return item.candidate.id == 20 && item.costs
                                          && item.costs->route > 0;
                               }),
            "the fixture covers both a zero-length route and a physical destination");

    const SourceRevision blockedRevision{78, 2};
    const auto blockedHost = world(2, true);
    const MovementSearchGraph blocked(
        fixture.source, blockedHost, checks, blockedRevision, preference);
    WorkBudget blockedWork(credits);
    const auto refused = rankDestinations(blocked,
                                          blockedRevision,
                                          {0},
                                          std::span(candidates).first(1),
                                          ranked,
                                          caps,
                                          blockedWork,
                                          fixture.memory);
    require(refused.status == SearchStatus::found
                && ranked[0].eligibility == DestinationEligibility::unreachable && !ranked[0].costs
                && fixture.memory.live == before,
            "a geometrically present target with no physically admitted route is unreachable");
}
void physicalRanking() {
    GroundFixture ground;
    nativeRanking(ground);
    VolumeFixture volume;
    nativeRanking(volume);
}

NavigationConfiguration rankConfiguration() {
    auto values = settings();
    values.routePreference = MovementRoutePreference{MovementRouteMode::fastest};
    auto resolved = NavigationConfigurationBuilder()
                        .common(values, {83, 1})
                        .requestPolicy({})
                        .resolve({83, 2}, 256);
    require(bool(resolved.configuration), "ranking profile");
    return *resolved.configuration;
}
class AnchorsOnly final : public GroundStateSampler {
public:
    SourceRevision version{84, 1};
    SourceRevision revision() const noexcept override {
        return version;
    }
    SearchSourceStatus
    sample(const GroundMesh&, std::uint32_t, Vec3, GroundStateSink&, WorkContext&) override {
        return SearchSourceStatus::ready;
    }
};
struct ReachProbe final : MovementTransitionSink {
    std::optional<MovementTransition> proposal;
    bool offer(const MovementTransition& edge) override {
        require(!proposal && edge.from.value == 0 && edge.target.value == 1,
                "single declared edge");
        proposal = edge;
        return true;
    }
};

enum class ReachCase {
    clear,
    shortFilter,
    velocity,
    support,
    blocked,
    projected
};

void checkGroundReach(
    GroundFixture& fixture, ReachCase scenario, bool automatic, WorkBudget& work, Memory& memory) {
    AnchorsOnly sampler;
    rgn_tests::BoxWorld world;
    auto first = fixture.initial;
    auto last = first;
    last.position.x += 2.09;
    const bool projected = scenario == ReachCase::projected;
    if (projected)
        last.position.y += 1.5;
    if (scenario == ReachCase::velocity)
        first.velocity.x = 30;
    if (scenario == ReachCase::support)
        last.support = MovementSupport{2};
    if (scenario == ReachCase::blocked)
        world.obstacles.push_back(*Aabb::fromCorners({1.9, .1, .9}, {2.1, .3, 1.1}));
    const std::array anchors{first, last};
    const std::array times{1.0};
    const MovementDescription spec{{20, 100, 2.3, 1},
                                   projected ? MovementMetric::gravityPlane
                                             : MovementMetric::spatial,
                                   {1, 0, 0},
                                   MovementContact::endpointSupport,
                                   EndpointSupport::required,
                                   {},
                                   {},
                                   false};
    const double radius = scenario == ReachCase::shortFilter ? 2.0
                          : projected                        ? 3.0
                                                             : spec.limits.maximumRange;
    const auto generation = automatic && scenario != ReachCase::shortFilter
                                ? MovementGeneration::automatic(times)
                                : MovementGeneration{radius, times};
    const std::array entries{MovementCatalogueInput{"step", {20, 1}, spec, generation}};
    auto built = MovementCatalogueBuilder().entries(entries).build(
        {40, 1}, {1, 4, 1, 1 << 20}, work, memory);
    require(bool(built.catalogue), "ground reach catalogue");
    const std::array choices{built.catalogue->find("step")->choice()};
    auto generated = buildGroundMovementSource(
        *fixture.mesh, sampler, choices, {1}, {8, 1}, {2, 1 << 20}, {22, 1}, work, memory, anchors);
    require(bool(generated.source), "two-anchor reach fixture");
    WorkContext context{work, memory};
    ReachProbe sink;
    require(generated.source->expand({0}, sink, context) == SearchSourceStatus::ready,
            "complete reach query");
    if (scenario == ReachCase::shortFilter) {
        require(!sink.proposal, "explicit shorter generation cap prunes before prediction");
        const auto control = prepareMovement(
            *choices.front().model, {first, last, {1}, 1}, world, checks, work, memory);
        require(control.status == MovementStatus::ready,
                "model accepts the filtered 2.09 movement");
        return;
    }
    require(bool(sink.proposal), "2.09 must be proposed");
    const auto& edge = *sink.proposal;
    if (projected) {
        require((last.position - first.position).length() > spec.limits.maximumRange,
                "inclined 3D distance");
        require(edge.model->predict(edge.request, {0, -10, 0}, context).status
                    == MovementStatus::ready,
                "projected reach permits the elevated proposal before host support validation");
        return;
    }
    auto result = prepareMovement(*edge.model, edge.request, world, checks, work, memory);
    if (scenario == ReachCase::clear)
        require(result.status == MovementStatus::ready && result.candidate, "supported passage");
    else {
        const auto expected = scenario == ReachCase::support    ? MovementRefusal::support
                              : scenario == ReachCase::velocity ? MovementRefusal::velocity
                                                                : MovementRefusal::collision;
        require(result.status == MovementStatus::refused && result.refusal == expected
                    && !result.candidate,
                "independent physical refusal");
    }
}
void groundReach(unsigned count, bool automatic, bool measure = false) {
    GroundFixture fixture;
    for (unsigned i = 0; i < count; ++i) {
        WorkBudget work(credits);
        Memory memory;
        const auto start = std::chrono::steady_clock::now();
        for (const auto scenario : {ReachCase::clear,
                                    ReachCase::shortFilter,
                                    ReachCase::velocity,
                                    ReachCase::support,
                                    ReachCase::blocked,
                                    ReachCase::projected})
            checkGroundReach(fixture, scenario, automatic, work, memory);
        const auto elapsed = std::chrono::steady_clock::now() - start;
        require(!memory.live, "reach sweep releases its source and catalogue");
        if (measure)
            std::printf("reach %lld %llu %zu %zu\n",
                        static_cast<long long>(
                            std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count()),
                        static_cast<unsigned long long>(work.used()),
                        memory.allocations,
                        memory.peak);
    }
}
std::shared_ptr<const CatalogueMovement>
modelReach(MovementMetric metric, WorkBudget& work, Memory& memory) {
    const std::array durations{1.0, 2.0};
    const MovementDescription spec{{20, 100, 2.3, 2},
                                   metric,
                                   {1, 0, 0},
                                   MovementContact::endpointSupport,
                                   EndpointSupport::any,
                                   {},
                                   {},
                                   false};
    const std::array entries{
        MovementCatalogueInput{"step", {20, 1}, spec, MovementGeneration::automatic(durations)}};
    auto built = MovementCatalogueBuilder().entries(entries).build(
        {41, 1}, {1, 4, 2, 1 << 20}, work, memory);
    require(bool(built.catalogue), "finite reach catalogue");
    return built.catalogue->find("step");
}

void denseGroundReach() {
    GroundFixture fixture;
    WorkBudget work(credits);
    auto& memory = fixture.memory;
    std::vector<MovementState> anchors;
    for (int i = 0; i < 128; ++i) {
        auto state = fixture.initial;
        state.position.x += static_cast<double>(i) / 20;
        anchors.push_back(state);
        state.velocity.x = 1;
        state.hostState = 1;
        anchors.push_back(state);
    }
    for (auto metric : {MovementMetric::spatial, MovementMetric::gravityPlane}) {
        AnchorsOnly sampler;
        const auto entry = modelReach(metric, work, memory);
        const std::array choices{entry->choice()};
        const auto build = [&](std::size_t capacity) {
            return buildGroundMovementSource(*fixture.mesh,
                                             sampler,
                                             choices,
                                             {1},
                                             {8, 1},
                                             {capacity, 1 << 20},
                                             {22, 1},
                                             work,
                                             memory,
                                             anchors);
        };
        auto shortSource = build(anchors.size() - 1);
        require(shortSource.status == SearchSourceStatus::stateLimit && !shortSource.source,
                "capacity cannot silently drop a terminal variant");
        auto generated = build(anchors.size());
        require(generated.source && generated.source->states().size() == anchors.size(),
                "dense anchors");
        const auto resident = memory.live;
        WorkBudget budget(credits);
        WorkContext context{budget, memory};
        Proposals proposals;
        require(generated.source->expand({0}, proposals, context) == SearchSourceStatus::ready,
                "dense query");
        std::size_t ordinal{};
        for (std::size_t target = 1; target < anchors.size(); ++target) {
            if (metric == MovementMetric::spatial
                && (anchors[target].position - anchors.front().position).length() > 2.3)
                continue;
            for (double duration : entry->choice().durations) {
                const auto& edge = proposals.values.at(ordinal++);
                require(edge.target.value == target && edge.request.terminal == anchors[target]
                            && edge.request.duration == duration,
                        "every eligible variant in canonical order");
            }
        }
        require(ordinal == proposals.values.size() && memory.live == resident,
                "exact output without retained edges");
        WorkBudget cut(budget.used() - 1);
        WorkContext limited{cut, memory};
        Proposals partial;
        require(generated.source->expand({0}, partial, limited) == SearchSourceStatus::workLimit,
                "partial discovery never declares completion");
        ++sampler.version.revision;
        Proposals stale;
        require(generated.source->expand({0}, stale, context) == SearchSourceStatus::stale
                    && stale.values.empty(),
                "new sampling policy invalidates old proposals");
        std::printf("dense reach states=%zu proposals=%zu work=%llu resident=%zu\n",
                    anchors.size(),
                    ordinal,
                    static_cast<unsigned long long>(budget.used()),
                    generated.statistics.residentBytes);
    }
}

void volumeReach() {
    VolumeFixture fixture;
    WorkBudget work(credits);
    WorkContext context{work, fixture.memory};
    const auto entry = modelReach(MovementMetric::spatial, work, fixture.memory);
    const std::array choices{entry->choice()};
    const std::array<VolumeMovementVariant, 2> variants{{{{}, 0}, {{.25, 0, 0}, 1}}};
    const auto build = [&](std::uint64_t cap) {
        return buildVolumeMovementSource(*fixture.opaque,
                                         fixture.initial,
                                         fixture.terminal,
                                         variants,
                                         choices,
                                         {1},
                                         {1 << 20, 1 << 20, cap},
                                         {33, 1},
                                         work,
                                         fixture.memory);
    };
    auto full = build(64);
    require(bool(full.source), "automatic Volume source");
    Proposals proposals;
    require(full.source->expand({0}, proposals, context) == SearchSourceStatus::ready
                && proposals.values.size() == 4,
            "two Volume velocities and two durations");
    for (std::size_t i = 0; i < proposals.values.size(); ++i) {
        const auto& request = proposals.values[i].request;
        require(request.terminal.velocity == variants[i / 2].velocity
                    && request.terminal.hostState == variants[i / 2].hostState
                    && request.duration == entry->choice().durations[i % 2],
                "retain Volume terminal semantics");
    }
    auto capped = build(3);
    Proposals limited;
    require(capped.source
                && capped.source->expand({0}, limited, context) == SearchSourceStatus::stateLimit,
            "proposal capacity is not disconnection");
    fixture.opaque->missingPoint = fixture.initial.position;
    auto unknown = build(64);
    Proposals missing;
    require(unknown.source
                && unknown.source->expand({0}, missing, context) == SearchSourceStatus::missingData,
            "unknown Volume cell is not disconnection");
}
void rankGroundAnchors() {
    GroundFixture fixture;
    AnchorsOnly sampler;
    const std::array times{2.0};
    const std::array<MovementChoice, 1> choices{{{model(false), 3, times}}};
    const auto host = world(1, false);
    SearchRegistry registry;
    auto builder = NavigationBuilder()
                       .body({1}, host)
                       .configuration(rankConfiguration())
                       .search(registry)
                       .movements(choices)
                       .ground(*fixture.mesh, sampler, {8, 1}, {128, 1 << 20});
    constexpr auto ground = NavigationSourceDomain::ground;
    auto intermediate = fixture.initial;
    intermediate.position.x = 4;
    std::array candidates{NavigationDestination{24, {ground, fixture.terminal}, true, 0},
                          NavigationDestination{88, {ground, intermediate}, true, 10}};
    auto request = agent({1}).from(ground, fixture.initial);
    WorkBudget disconnected(credits), work(credits);
    const auto reduced = builder.rank(
        request, std::span(candidates).first(1), {85, 1}, disconnected, fixture.memory);
    require(reduced.ranking
                && reduced.ranking->entries().front().eligibility
                       == DestinationEligibility::unreachable,
            "two endpoint anchors do not generate the missing intermediate step");
    auto ranked = builder.rank(request, candidates, {85, 2}, work, fixture.memory);
    require(ranked.ranking && ranked.ranking->entries().front().candidate.id == 24
                && ranked.ranking->entries().front().costs
                && ranked.ranking->entries().front().costs->route == 4,
            "terminal penalty chooses the far route through the other candidate");
    const auto rankedWork = work.used();
    auto built = ranked.ranking->open(24, {85, 3});
    require(built.plan && work.used() > rankedWork && ranked.ranking->entries().size() == 2
                && !ranked.ranking->open(88, {85, 4}).plan,
            "exactly one static plan opens from the ranking and keeps the same grant");
    ranked.ranking.reset();
    const auto report = built.plan->advance(std::numeric_limits<std::uint64_t>::max());
    const auto* route = built.plan->prepared();
    require(route && report.search.cost == 4 && route->phases().size() == 2
                && route->phases().front().candidate.request().terminal == intermediate
                && route->request().terminal == fixture.terminal,
            "the prepared itinerary preserves the intermediate candidate after ranking retirement");
}
void rankVolumeCoverage() {
    VolumeFixture fixture;
    const std::array times{2.0};
    const std::array variants{VolumeMovementVariant{{}, 0}};
    const std::array<MovementChoice, 1> choices{{{model(true), 100, times}}};
    SearchRegistry registry;
    const auto host = world(1, false);
    auto builder = NavigationBuilder()
                       .body({1}, host)
                       .configuration(rankConfiguration())
                       .search(registry)
                       .movements(choices)
                       .volume(*fixture.opaque, variants, {1 << 20, 1 << 20, 128});
    constexpr auto volume = NavigationSourceDomain::volume;
    const MovementState outside{{15, 2, 2}, {}, {}, 0};
    const std::array candidates{NavigationDestination{1, {volume, outside}, true, 0},
                                NavigationDestination{2, {volume, fixture.terminal}, true, 0},
                                NavigationDestination{3, {volume, fixture.initial}, true, 0}};
    auto request = agent({1}).from(volume, fixture.initial);
    WorkBudget work(credits), incompleteWork(credits);
    auto ranked = builder.rank(request, candidates, {86, 1}, work, fixture.memory);
    require(
        ranked.ranking && ranked.ranking->entries()[0].candidate.id == 3
            && ranked.ranking->entries()[0].costs && ranked.ranking->entries()[1].costs
            && ranked.ranking->entries()[0].costs->route == 0
            && ranked.ranking->entries()[1].candidate.id == 2
            && ranked.ranking->entries()[2].eligibility == DestinationEligibility::absent,
        "only covered Volume positions enter the graph and the origin keeps its exact identity");
    require(!ranked.ranking->open(1, {86, 2}).plan, "an absent destination has no plan");
    const auto expected = ranked.ranking->entries()[1].costs->route;
    auto chosen = ranked.ranking->open(2, {86, 3});
    require(chosen.plan
                && chosen.plan->advance(std::numeric_limits<std::uint64_t>::max()).search.cost
                       == expected
                && chosen.plan->prepared()
                && chosen.plan->prepared()->request().terminal == fixture.terminal,
            "selected Volume endpoint keeps the ranked physical cost and position");
    fixture.opaque->missingPoint = fixture.terminal.position;
    const auto incomplete =
        builder.rank(request, candidates, {86, 4}, incompleteWork, fixture.memory);
    require(!incomplete.ranking && incomplete.problem.source == SearchSourceStatus::missingData,
            "unknown Volume coverage refuses the whole ranking");
}
struct RankingSample {
    std::uint64_t microseconds{}, work{}, expansions{};
    std::size_t peak{}, allocations{};
};
void profileVolumeRanking(std::string_view layout, unsigned count, unsigned repetitions) {
    require((layout == "clustered" || layout == "spread") && count >= 1 && count <= 64
                && repetitions >= 1 && repetitions <= 30,
            "Volume ranking pilot: clustered|spread, 1..64 targets, 1..30 repetitions");
    using Clock = std::chrono::steady_clock;
    const auto elapsed = [](auto start) {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start).count());
    };
    VolumeFixture fixture;
    std::vector<MovementState> ports{fixture.initial};
    std::vector<DestinationCandidate> candidates;
    for (unsigned i = 0; i < count; ++i) {
        const Vec3 position =
            layout == "clustered"
                ? Vec3{.5 + i / 32.0, 1.5, 1.5}
                : Vec3{2 * (i % 4) + .75, 2 * ((i / 4) % 4) + .75, 2 * (i / 16) + .75};
        ports.push_back({position, {}, {}, 0});
        candidates.emplace_back(i + 1, SearchState{i + 1}, true, 0);
    }
    const std::array times{2.0};
    const std::array variants{VolumeMovementVariant{{}, 0}};
    const std::array<MovementChoice, 1> choices{{{model(true), 100, times}}};
    const auto host = world(1, false);
    const SearchLimits caps{1024, 1024, 1 << 22};
    const VolumeMovementLimits sourceLimits{1 << 20, 1 << 20, 1024};
    const MovementRoutePreference preference{MovementRouteMode::fastest};
    SearchRegistry search;
    constexpr auto fullSlice = std::numeric_limits<std::uint64_t>::max();
    const auto print = [](const char* name, RankingSample sample) {
        std::printf("%s=%llu,%llu,%llu,%zu,%zu ",
                    name,
                    static_cast<unsigned long long>(sample.microseconds),
                    static_cast<unsigned long long>(sample.work),
                    static_cast<unsigned long long>(sample.expansions),
                    sample.peak,
                    sample.allocations);
    };
    for (unsigned run = 0; run <= repetitions; ++run) {
        Memory sourceMemory;
        WorkBudget sourceWork(credits);
        const SourceRevision revision{87, run + 1};
        const auto begin = Clock::now();
        auto owned = buildVolumeMovementSource(*fixture.volume,
                                               ports,
                                               {0},
                                               {count},
                                               variants,
                                               choices,
                                               {1},
                                               sourceLimits,
                                               revision,
                                               sourceWork,
                                               sourceMemory);
        const auto buildTime = elapsed(begin);
        require(bool(owned.source), "benchmark source built");
        std::shared_ptr<MovementSource> source(std::move(owned.source));
        const MovementSearchGraph graph(source, host, checks, revision, preference);
        std::vector<DestinationRank> rows(count);
        std::vector<double> costs(count);
        const auto shared = [&] {
            Memory memory;
            WorkBudget work(credits);
            const auto started = Clock::now();
            const auto report =
                rankDestinations(graph, revision, {0}, candidates, rows, caps, work, memory);
            const auto time = elapsed(started);
            require(report.status == SearchStatus::found && memory.live == 0,
                    "benchmark ranking completed without retaining scratch");
            return RankingSample{
                time, work.used(), report.traversal.expansions, memory.peak, memory.allocations};
        };
        const auto independent = [&] {
            Memory memory;
            WorkBudget work(credits);
            const auto started = Clock::now();
            std::uint64_t expansions{};
            for (std::size_t i = 0; i < candidates.size(); ++i) {
                MovementSearchSpace single(
                    *source, *host, candidates[i].state, checks, revision, preference);
                auto query =
                    search.create(searchAlgorithms::dijkstra, single, {0}, work, caps, memory);
                require(bool(query.query), "benchmark independent search created");
                const auto result = query.query->advance(fullSlice);
                require(result.status == SearchStatus::found, "benchmark target is reachable");
                expansions += result.statistics.expansions;
                costs[i] = result.cost;
            }
            return RankingSample{
                elapsed(started), work.used(), expansions, memory.peak, memory.allocations};
        };
        RankingSample together, separately;
        if (run % 2) {
            together = shared();
            separately = independent();
        } else {
            separately = independent();
            together = shared();
        }
        for (const auto& row : rows)
            require(row.costs && row.costs->route == costs.at(row.candidate.id - 1),
                    "every benchmark route retains its exact independent cost");
        if (run == 0)
            continue;
        std::printf("layout=%.*s targets=%u run=%u ",
                    static_cast<int>(layout.size()),
                    layout.data(),
                    count,
                    run);
        print("build",
              {buildTime, sourceWork.used(), 0, sourceMemory.peak, sourceMemory.allocations});
        print("shared", together);
        print("independent", separately);
        std::printf("retained=%zu\n", sourceMemory.live);
    }
}
unsigned profileNumber(std::string_view value) {
    unsigned number{};
    const auto converted = std::from_chars(value.data(), value.data() + value.size(), number);
    require(converted.ec == std::errc{} && converted.ptr == value.data() + value.size(),
            "profile expects a complete unsigned number");
    return number;
}
}
int main(int argc, char** argv) {
    try {
        if (argc == 3
            && (std::string_view(argv[1]) == "profile-ground-reach"
                || std::string_view(argv[1]) == "profile-model-reach")) {
            groundReach(
                profileNumber(argv[2]), std::string_view(argv[1]) == "profile-model-reach", true);
            return 0;
        }
        if (argc == 5 && std::string_view(argv[1]) == "profile-volume-ranking") {
            profileVolumeRanking(argv[2], profileNumber(argv[3]), profileNumber(argv[4]));
            return 0;
        }
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "ground")
            ground();
        else if (category == "volume")
            volume();
        else if (category == "repair")
            repair();
        else if (category == "resources")
            resources();
        else if (category == "validity")
            validity();
        else if (category == "flow-field")
            flowField();
        else if (category == "destination-ranking")
            physicalRanking();
        else if (category == "rank-ground") {
            rankGroundAnchors();
            groundReach(1, false);
            groundReach(1, true);
            denseGroundReach();
        } else if (category == "rank-volume") {
            rankVolumeCoverage();
            volumeReach();
        } else
            return 2;
        std::printf("PASS movement graph %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "movement graph: %s\n", error.what());
        return 1;
    }
}
