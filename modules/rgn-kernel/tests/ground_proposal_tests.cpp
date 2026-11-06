// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/planning/ground_movement.h>
#include "support/tracking_resource.h"
#include <array>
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

struct AnchorWorld final : GroundMesh, GroundStateSampler {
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

    const auto maximum = std::numeric_limits<double>::max();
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
        else
            return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Ground proposals: %s\n", error.what());
        return 1;
    }
}
