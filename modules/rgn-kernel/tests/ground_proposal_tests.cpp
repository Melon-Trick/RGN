// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/planning/ground_movement.h>
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
using Status = SearchSourceStatus;
using rgn_tests::TrackingResource;
constexpr MovementBody body{11};
constexpr SourceRevision sourceRevision{17, 1};
constexpr std::uint64_t credits = 1000000;
constexpr std::size_t bytes = 1 << 20;

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

struct AnchorWorld : GroundMesh, GroundStateSampler {
    SourceRevision version{13, 1};
    std::span<const Vec3> vertices() const noexcept override {
        return {};
    }
    std::span<const GroundPolygon> polygons() const noexcept override {
        return {};
    }
    std::span<const GroundCorner> corners() const noexcept override {
        return {};
    }
    GroundFrame frame() const noexcept override {
        return {{}, GroundUpAxis::positiveY};
    }
    GroundSettings settings() const noexcept override {
        return {1, 1, 3, 0, 0, 45, 1, 0, 0, 0, 3, 0};
    }
    SourceRevision revision() const noexcept override {
        return version;
    }
    Status sample(const GroundMesh&, std::uint32_t, Vec3, GroundStateSink&, WorkContext&) override {
        return Status::invalid;
    }
};

struct Fixture {
    AnchorWorld world;
    TrackingResource memory;
    std::array<double, 2> times{1, 2};
    std::array<MovementChoice, 2> choices;

    Fixture(double shortReach, double longReach)
        : choices{
              {{model(1), shortReach, std::span(times).first(1)}, {model(2), longReach, times}}} {}

    static std::shared_ptr<const MovementModel> model(std::uint64_t revision) {
        auto built = MovementBuilder()
                         .kinematics({10, 10, 10, 2}, MovementMetric::spatial)
                         .objective({1, 0, 0})
                         .contacts(MovementContact::continuousSupport, EndpointSupport::required)
                         .velocityTransfer(std::nullopt)
                         .controlAcceleration(std::nullopt)
                         .build({19, revision});
        require(bool(built.model), "declarative model fixture");
        return built.model;
    }

    GroundMovementBuild
    build(std::span<const MovementState> anchors, WorkBudget& work, std::size_t limit = bytes) {
        return buildGroundMovementSource(world,
                                         world,
                                         choices,
                                         body,
                                         {1, 0},
                                         {anchors.size(), limit},
                                         sourceRevision,
                                         work,
                                         memory,
                                         anchors);
    }
};

MovementState anchor(Vec3 point, std::uint64_t identity) {
    return {point,
            {static_cast<double>(identity % 3), 0, 0},
            MovementSupport{1 + identity % 2},
            identity};
}

struct Collector final : MovementTransitionSink {
    std::vector<MovementTransition> transitions;
    AnchorWorld* invalidate{};
    bool stop{};
    bool offer(const MovementTransition& transition) override {
        transitions.push_back(transition);
        if (invalidate)
            ++invalidate->version.revision;
        return !stop;
    }
};

bool same(const MovementTransition& a, const MovementTransition& b) {
    return a.from == b.from && a.target == b.target && a.action == b.action && a.model == b.model
           && a.request.initial == b.request.initial && a.request.terminal == b.request.terminal
           && a.request.body.value == b.request.body.value
           && a.request.duration == b.request.duration;
}

void compare(Fixture& fixture, std::span<const MovementState> anchors) {
    WorkBudget construction(credits), query(credits);
    auto built = fixture.build(anchors, construction);
    require(built.status == Status::ready && built.source->states().size() == anchors.size(),
            "anchor-only source constructed");
    WorkContext context{query, *std::pmr::null_memory_resource()};
    for (bool reverse : {false, true}) {
        for (std::size_t focus = 0; focus < anchors.size(); ++focus) {
            Collector actual;
            const auto status = reverse ? built.source->incoming({focus}, actual, context)
                                        : built.source->expand({focus}, actual, context);
            require(status == Status::ready, "complete enumeration");
            std::size_t cursor{};
            for (std::size_t other = 0; other < anchors.size(); ++other) {
                if (focus == other)
                    continue;
                const auto from = reverse ? other : focus, to = reverse ? focus : other;
                const auto distance = (anchors[to].position - anchors[from].position).length();
                std::uint64_t option{};
                for (const auto& choice : fixture.choices) {
                    for (double duration : choice.durations) {
                        const SearchAction action{(from * anchors.size() + to) * 3 + option++};
                        if (distance > choice.maximumDistance)
                            continue;
                        const MovementTransition expected{
                            {from},
                            {to},
                            action,
                            choice.model,
                            {anchors[from], anchors[to], body, duration}};
                        require(cursor < actual.transitions.size()
                                    && same(actual.transitions[cursor++], expected),
                                "matches exhaustive ordered proposals");
                        const auto decoded = built.source->describe(action, context);
                        require(decoded.status == Status::ready
                                    && same(*decoded.transition, expected),
                                "describe keeps original action and kinematics");
                    }
                }
            }
            require(cursor == actual.transitions.size(), "no spurious proposals");
        }
    }
}

void parity() {
    Fixture fixture(0, 13);
    std::vector<MovementState> anchors;
    compare(fixture, anchors);
    // Same position carries distinct velocity, support and host state. Interleave
    // spatially distant IDs as well, so spatial order cannot stand in for ID order.
    for (std::uint64_t i = 0; i < 81; ++i) {
        const auto group = static_cast<double>((17 * i) % 41);
        anchors.push_back(anchor({group * 11, group * 3, -group * 4}, i));
    }
    compare(fixture, std::span(anchors).first(7));
    compare(fixture, anchors);
}

void boundaries() {
    const auto edge = std::nextafter(5., 6.);
    Fixture fixture(5, edge);
    std::vector<MovementState> anchors;
    for (double position : {0., 5., edge, std::nextafter(edge, 6.), 20., -40., 60.}) {
        for (int variant = 0; variant < 9; ++variant)
            anchors.push_back(anchor({position, 0, 0}, anchors.size()));
    }
    anchors[1].position = {3, 4, 0};
    anchors[2].position = {3, 0, 4};
    anchors[3].position = {std::numeric_limits<double>::denorm_min(), 0, 0};
    compare(fixture, anchors);

    for (auto& state : anchors)
        state.position.x += 0x1p53;
    compare(fixture, anchors);

    const auto tiny = std::numeric_limits<double>::denorm_min();
    Fixture subnormal(0, tiny);
    std::vector<MovementState> tinyAnchors;
    for (std::uint64_t id = 0; id < 40; ++id)
        tinyAnchors.push_back(anchor({static_cast<double>(id / 8) * tiny, 0, 0}, id));
    compare(subnormal, tinyAnchors);

    const auto maximum = std::numeric_limits<double>::max();
    Fixture wide(5, maximum);
    compare(wide, std::span(anchors).first(16));
    anchors.front().position = {-maximum, 0, 0};
    anchors[1].position = anchors.front().position;
    anchors.back().position = {maximum, 0, 0};
    WorkBudget work(credits);
    auto built = fixture.build(anchors, work);
    require(built.status == Status::ready, "extreme coordinates accepted as anchors");
    Collector output;
    WorkContext context{work, *std::pmr::null_memory_resource()};
    require(built.source->expand({0}, output, context) == Status::numericRange
                && output.transitions.size() == 3 && output.transitions.front().target.value == 1,
            "ordered prefix and overflow preserved outside reach");
}

void resources() {
    Fixture fixture(1, 1);
    std::vector<MovementState> anchors;
    for (std::uint64_t i = 0; i < 512; ++i)
        anchors.push_back(anchor({static_cast<double>(i) * 10, 0, 0}, i));
    anchors[1].position.x = 1;
    WorkBudget construction(credits);
    auto built = fixture.build(anchors, construction);
    require(built.status == Status::ready && built.statistics.residentBytes == fixture.memory.live,
            "construction accounts for retained index");
    Collector output;
    WorkBudget local(96);
    WorkContext context{local, *std::pmr::null_memory_resource()};
    require(built.source->expand({0}, output, context) == Status::ready
                && output.transitions.size() == 3,
            "sparse query finishes below one credit per remote state without scratch");
    WorkBudget empty(0);
    WorkContext exhausted{empty, *std::pmr::null_memory_resource()};
    Collector none;
    require(built.source->incoming({0}, none, exhausted) == Status::workLimit
                && none.transitions.empty(),
            "bounded traversal refuses before emission");
    built.source.reset();
    WorkBudget insufficient(construction.used() - 1);
    auto limited = fixture.build(anchors, insufficient);
    require(limited.status == Status::workLimit && !limited.source && fixture.memory.live == 0,
            "partial index destroyed on work refusal");
    WorkBudget ample(credits);
    limited = fixture.build(anchors, ample, built.statistics.residentBytes - 1);
    require(limited.status == Status::memoryLimit && !limited.source && fixture.memory.live == 0,
            "construction bytes refusal releases all blocks");
}

void revisions() {
    Fixture fixture(1, 2);
    std::vector<MovementState> anchors(40, anchor({}, 0));
    WorkBudget work(credits);
    auto built = fixture.build(anchors, work);
    require(built.status == Status::ready, "revision fixture constructed");
    WorkContext context{work, *std::pmr::null_memory_resource()};
    Collector stopped;
    stopped.stop = true;
    require(built.source->expand({0}, stopped, context) == Status::invalid
                && stopped.transitions.size() == 1,
            "consumer stop propagates across index");
    Collector stale;
    stale.invalidate = &fixture.world;
    require(built.source->incoming({0}, stale, context) == Status::stale
                && stale.transitions.size() == 1 && built.source->revision() != sourceRevision,
            "revision change stops remaining emissions");
    require(built.source->describe(stale.transitions.front().action, context).status
                == Status::stale,
            "issued action cannot be described under stale inputs");
}

struct SampleWorld final : AnchorWorld {
    const std::array<Vec3, 4> points{{{0, 0, 0}, {32, 0, 0}, {32, 0, 1}, {0, 0, 1}}};
    const std::array<GroundCorner, 4> edges{{{0, {}}, {1, {}}, {2, {}}, {3, {}}}};
    const std::array<GroundPolygon, 1> faces{{{0, 4, {16, 0, .5}}}};
    std::size_t samples{};
    std::span<const Vec3> vertices() const noexcept override {
        return points;
    }
    std::span<const GroundPolygon> polygons() const noexcept override {
        return faces;
    }
    std::span<const GroundCorner> corners() const noexcept override {
        return edges;
    }
    Status sample(const GroundMesh&,
                  std::uint32_t,
                  Vec3 point,
                  GroundStateSink& sink,
                  WorkContext&) override {
        ++samples;
        if (!sink.offer(anchor(point, 0)) || !sink.offer(anchor(point, 1)))
            return Status::invalid;
        return Status::ready;
    }
};

void shared() {
    Fixture fixture(1, 3);
    SampleWorld geometry, policy, actor, peer;
    TrackingResource sharedMemory, actorMemory, peerMemory;
    WorkBudget work(credits);
    const GroundMovementSettings settings{1, 0};
    const GroundMovementLimits limits{512, bytes};
    const std::array anchors{anchor({1, 0, 0}, 2), anchor({25, 0, 0}, 3)};
    const auto buildOwned = [&](std::span<const MovementState> exact) {
        return buildGroundMovementSource(geometry,
                                         actor,
                                         fixture.choices,
                                         body,
                                         settings,
                                         limits,
                                         sourceRevision,
                                         work,
                                         fixture.memory,
                                         exact);
    };
    auto table = buildGroundSampleSet(geometry, policy, settings, limits, work, sharedMemory);
    auto owned = buildOwned(anchors);
    require(table.samples && owned.source && table.statistics.states > 8,
            "both paths sample and index the same geometry");
    const auto buildView = [&](GroundStateSampler& sampler,
                               MovementBody identity,
                               TrackingResource& memory,
                               GroundMovementLimits budget,
                               std::span<const MovementState> exact) {
        return buildGroundMovementView(table.samples,
                                       sampler,
                                       fixture.choices,
                                       identity,
                                       budget,
                                       sourceRevision,
                                       work,
                                       memory,
                                       exact);
    };
    auto view = buildView(actor, body, actorMemory, limits, anchors);
    auto other = buildView(peer, {body.value + 1}, peerMemory, limits, anchors);
    require(view.source && other.source && peer.samples == 0
                && view.statistics.work < owned.statistics.work
                && view.statistics.residentBytes < owned.statistics.residentBytes / 8
                && view.statistics.residentBytes == actorMemory.live
                && view.statistics.states == owned.statistics.states
                && table.statistics.residentBytes == sharedMemory.live,
            "two views reuse one table and keep their own bounded payloads");
    WorkBudget ownedQuery(credits), viewQuery(credits);
    WorkContext ownedContext{ownedQuery, *std::pmr::null_memory_resource()};
    WorkContext viewContext{viewQuery, *std::pmr::null_memory_resource()};
    for (std::size_t id = 0; id < owned.source->states().size(); ++id) {
        require(view.source->state({id}, viewContext).state
                    == owned.source->state({id}, ownedContext).state,
                "the shared view preserves exact anchors and ordered state variants");
        for (const bool incoming : {false, true}) {
            Collector a, b;
            const auto collect =
                [&](MovementSource& source, Collector& output, WorkContext& context) {
                    return incoming ? source.incoming({id}, output, context)
                                    : source.expand({id}, output, context);
                };
            require(collect(*owned.source, a, ownedContext) == Status::ready
                        && collect(*view.source, b, viewContext) == Status::ready
                        && std::ranges::equal(a.transitions, b.transitions, same),
                    "the same ordered actions are available in both directions");
            for (const auto& offered : b.transitions) {
                const auto before = owned.source->describe(offered.action, ownedContext);
                const auto after = view.source->describe(offered.action, viewContext);
                require(before.transition && after.transition
                            && same(*before.transition, *after.transition)
                            && same(*after.transition, offered),
                        "shared action decoding preserves the exact movement request");
            }
        }
    }
    WorkContext context{work, *std::pmr::null_memory_resource()};
    const auto maximum = std::numeric_limits<double>::max();
    const std::array extreme{
        anchor({-maximum, 0, 0}, 0), anchor({-maximum, 0, 0}, 1), anchor({maximum, 0, 0}, 2)};
    auto extremeOwned = buildOwned(extreme);
    auto extremeView = buildView(actor, body, actorMemory, limits, extreme);
    Collector oldPrefix, newPrefix;
    require(extremeOwned.source && extremeView.source
                && extremeOwned.source->expand({0}, oldPrefix, context) == Status::numericRange
                && extremeView.source->expand({0}, newPrefix, context) == Status::numericRange
                && !oldPrefix.transitions.empty()
                && std::ranges::equal(oldPrefix.transitions, newPrefix.transitions, same),
            "unsafe combined extents retain the same ordered prefix and numeric refusal");
    extremeView.source.reset();
    Collector peerMoves;
    require(other.source->expand({0}, peerMoves, context) == Status::ready
                && !peerMoves.transitions.empty()
                && peerMoves.transitions.front().request.body.value == body.value + 1,
            "each request retains its own body identity");
    auto limited = buildView(actor, body, actorMemory, {table.statistics.states, bytes}, anchors);
    require(limited.status == Status::stateLimit && !limited.source,
            "the view state quota includes the shared table and its anchors");
    limited = buildView(actor, body, actorMemory, {512, 0}, anchors);
    require(limited.status == Status::memoryLimit && !limited.source,
            "private byte exhaustion preserves the existing views");
    auto refusedTable =
        buildGroundSampleSet(geometry, policy, settings, {512, 0}, work, sharedMemory);
    require(refusedTable.status == Status::memoryLimit && !refusedTable.samples
                && sharedMemory.live == table.statistics.residentBytes,
            "table quota failure publishes no new table");

    table.samples.reset();
    require(other.source->state({2}, context).status == Status::ready,
            "the view pins the table after the publishing handle is released");
    ++actor.version.revision;
    require(view.source->state({0}, context).status == Status::stale
                && other.source->state({0}, context).status == Status::ready,
            "one body revision invalidates only its own view");
    ++policy.version.revision;
    require(other.source->state({0}, context).status == Status::stale,
            "the shared policy revision invalidates all its views");
    view.source.reset();
    other.source.reset();
    require(!sharedMemory.live && !actorMemory.live && !peerMemory.live,
            "the last view releases its table and private allocations");
    std::printf(
        "ground sample set states=%zu shared=%zu owned=%zu view=%zu build=%llu/%llu/%llu query=%llu/%llu\n",
        table.statistics.states,
        table.statistics.residentBytes,
        owned.statistics.residentBytes,
        view.statistics.residentBytes,
        static_cast<unsigned long long>(table.statistics.work),
        static_cast<unsigned long long>(owned.statistics.work),
        static_cast<unsigned long long>(view.statistics.work),
        static_cast<unsigned long long>(ownedQuery.used()),
        static_cast<unsigned long long>(viewQuery.used()));
}

struct CountingSink final : MovementTransitionSink {
    std::uint64_t offered{}, digest{};

    bool offer(const MovementTransition& transition) override {
        ++offered;
        // Keep an order-dependent witness without retaining any transitions.
        constexpr std::uint64_t hashPrime = 1099511628211ULL;
        digest = (digest ^ transition.action.value) * hashPrime;
        return true;
    }
};

void profileProposals(bool dense) {
    constexpr std::size_t states = 512, repetitions = 48, blockSize = 8;
    const double spacing = dense ? 2 : 20;
    Fixture fixture(5, 13);
    std::vector<MovementState> anchors;
    anchors.reserve(states);
    for (std::size_t id = 0; id < states; ++id)
        anchors.push_back(anchor(
            {static_cast<double>(id / blockSize) * spacing, 0, static_cast<double>(id % blockSize)},
            id));
    WorkBudget construction(credits);
    auto built = fixture.build(anchors, construction);
    require(built.status == Status::ready, "profile source constructed");
    WorkBudget work(std::numeric_limits<std::uint64_t>::max());
    WorkContext context{work, *std::pmr::null_memory_resource()};
    CountingSink sink;
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t round = 0; round < repetitions; ++round) {
        for (std::size_t focus = 0; focus < states; ++focus) {
            require(built.source->expand({focus}, sink, context) == Status::ready
                        && built.source->incoming({focus}, sink, context) == Status::ready,
                    "profile enumerates both directions without scratch");
        }
    }
    const auto elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    require(fixture.memory.live == built.statistics.residentBytes, "queries retain no new bytes");
    std::uint64_t stateTests{}, optionTests{}, expectedOffers{};
    const double maximumReach = fixture.choices.back().maximumDistance;
    // Each eight-ID leaf has a constant X and the same Y and Z bounds.
    // Derive leaf state visits from X alone, outside the measured loop.
    for (const auto& from : anchors) {
        for (const auto& to : anchors) {
            if (std::abs(to.position.x - from.position.x) / 2 <= maximumReach)
                ++stateTests;
            if (&from == &to)
                continue;
            const auto distance = (to.position - from.position).length();
            if (distance <= maximumReach) {
                for (const auto& choice : fixture.choices) {
                    optionTests += choice.durations.size();
                    if (distance <= choice.maximumDistance)
                        expectedOffers += choice.durations.size();
                }
            }
        }
    }
    constexpr auto sweeps = 2 * repetitions;
    stateTests *= sweeps;
    optionTests *= sweeps;
    require(work.used() >= stateTests + optionTests && sink.offered == expectedOffers * sweeps,
            "profile accounting matches the grid oracle");
    const auto boxVisits = work.used() - stateTests - optionTests;
    std::printf("ground-proposal-profile dense=%d queries=%zu offers=%llu digest=%llu work=%llu "
                "boxes=%llu states=%llu options=%llu resident=%zu peak=%zu ms=%.3f\n",
                dense,
                2 * states * repetitions,
                static_cast<unsigned long long>(sink.offered),
                static_cast<unsigned long long>(sink.digest),
                static_cast<unsigned long long>(work.used()),
                static_cast<unsigned long long>(boxVisits),
                static_cast<unsigned long long>(stateTests),
                static_cast<unsigned long long>(optionTests),
                built.statistics.residentBytes,
                built.statistics.peakBytes,
                elapsed);
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "parity")
            parity();
        else if (category == "boundaries")
            boundaries();
        else if (category == "resources")
            resources();
        else if (category == "revisions")
            revisions();
        else if (category == "shared")
            shared();
        else if (category == "profile") {
            profileProposals(false);
            profileProposals(true);
        } else
            return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Ground proposals: %s\n", error.what());
        return 1;
    }
}
