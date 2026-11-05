// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/planning/ground_search.h>
#include <rgn/movement/movement_builder.h>
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {
using namespace rgn;
constexpr MovementBody body{41};
constexpr MovementSupport lowSupport{1}, highSupport{2};
constexpr SourceRevision walkRevision{20, 1}, transferRevision{20, 2};
constexpr double half = .25, acceleration = 8, step = .125;
constexpr std::uint64_t credits = 1000000;
constexpr SearchLimits searchLimits{256, 4096, 1 << 20};
const GroundMovementLimits sourceLimits{128, 1 << 18};
const MovementChecks checks{4096, 1e-7, 1e-7};

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

struct Deck {
    MovementSupport support;
    double xMax, top;
    double referenceY() const noexcept {
        return top + half;
    }
    bool supports(Vec3 p) const noexcept {
        return p.y == referenceY() && p.x >= half && p.x <= xMax - half && p.z >= half
               && p.z <= 8 - half;
    }
};
constexpr Deck lower{lowSupport, 16, 0}, upper{highSupport, 8, 4};

struct World final : MovementWorld, GroundStateSampler {
    GroundFrame frame;
    SourceRevision version{21, 1};

    explicit World(GroundFrame frame) : frame(frame) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    Vec3 gravity() const noexcept override {
        return *GroundFrame({}, frame.up).toWorld({0, -acceleration, 0});
    }
    MovementState state(Vec3 p, MovementSupport support) const {
        return {*frame.toWorld(p), {}, support, 0};
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t polygon,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        if (!context.work.consume(1))
            return SearchSourceStatus::workLimit;
        const auto height = mesh.polygons()[polygon].center.y;
        for (const auto& deck : {lower, upper}) {
            if (std::abs(height - deck.top) > mesh.settings().cellHeight)
                continue;
            local.y = deck.referenceY();
            if (deck.supports(local) && !sink.offer(state(local, deck.support)))
                return SearchSourceStatus::invalid;
            return SearchSourceStatus::ready;
        }
        return SearchSourceStatus::invalid;
    }
    std::optional<MovementSupport> contact(Vec3 p) const noexcept {
        for (const auto& deck : {lower, upper})
            if (deck.supports(p))
                return deck.support;
        return {};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& path,
                               WorkContext& context) override {
        const auto answer = [&](MovementStatus status,
                                MovementRefusal refusal = MovementRefusal::none) {
            return MovementBodyCheck{status, refusal, MovementCoverage::wholeMovement, version};
        };
        if (!context.work.consume(1))
            return answer(MovementStatus::workLimit);
        const auto& request = candidate.request();
        const auto a = frame.toLocal(request.initial.position);
        const auto b = frame.toLocal(request.terminal.position);
        if (request.body.value != body.value || !a || !b)
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        if (request.initial.hostState != 0 || request.terminal.hostState != 0)
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        if (!request.initial.support || !request.terminal.support
            || contact(*a) != request.initial.support || contact(*b) != request.terminal.support)
            return answer(MovementStatus::refused, MovementRefusal::support);
        if (request.initial.velocity != Vec3{} || request.terminal.velocity != Vec3{})
            return answer(MovementStatus::refused, MovementRefusal::velocity);

        // This host declares two immutable models and zero endpoint velocities.
        // The rest-to-rest planar cubic lies on the line joining its endpoints.
        // Each deck's supported reference region is convex and the other deck
        // is separated vertically by more than the entire body height.
        if (candidate.modelRevision() == walkRevision
            && candidate.program().contact == MovementContact::continuousSupport)
            return request.initial.support == request.terminal.support
                       ? answer(MovementStatus::ready)
                       : answer(MovementStatus::refused, MovementRefusal::support);
        if (candidate.modelRevision() != transferRevision
            || candidate.program().contact != MovementContact::takeoffAndLanding
            || request.initial.support != highSupport || request.terminal.support != lowSupport)
            return answer(MovementStatus::refused, MovementRefusal::capability);

        const auto midpoint = path.duration() / 2;
        const auto middle = path.bounds(midpoint, midpoint);
        const auto lastHalf = path.bounds(midpoint, path.duration());
        if (middle.status != MovementStatus::ready)
            return answer(middle.status);
        if (lastHalf.status != MovementStatus::ready)
            return answer(lastHalf.status);
        if (!middle.bounds || !lastHalf.bounds)
            return answer(MovementStatus::invalidInput);
        const auto midBounds = local(*middle.bounds), exitBounds = local(*lastHalf.bounds);
        if (!midBounds || !exitBounds)
            return answer(MovementStatus::numericRange);
        // Known ballistic vertical motion is concave. Its first half remains
        // above the upper deck if its two endpoints do. Both full endpoints
        // are above the lower deck. The entire second half must clear the
        // upper deck horizontally. Constant work/scratch apart from two
        // model bounds callbacks. This is the declared transfer capability.
        if (midBounds->minimum().y < upper.referenceY()
            || exitBounds->minimum().x <= upper.xMax + half)
            return answer(MovementStatus::refused, MovementRefusal::capability);
        return answer(MovementStatus::ready);
    }

private:
    std::optional<Aabb> local(const Aabb& box) const {
        const auto a = frame.toLocal(box.minimum()), b = frame.toLocal(box.maximum());
        if (!a || !b)
            return {};
        return Aabb::fromCorners(
            {std::min(a->x, b->x), std::min(a->y, b->y), std::min(a->z, b->z)},
            {std::max(a->x, b->x), std::max(a->y, b->y), std::max(a->z, b->z)});
    }
};

std::shared_ptr<const MovementModel> model(bool transfer) {
    const GravityTransfer ballistic{{0, 16}, {-16, 0}, {0, 16}, {0, 16}};
    auto built = MovementBuilder()
                     .kinematics({64, 128, 16, 2}, MovementMetric::gravityPlane)
                     .objective({1, transfer ? 4. : 0., 0})
                     .contacts(transfer ? MovementContact::takeoffAndLanding
                                        : MovementContact::continuousSupport,
                               EndpointSupport::required)
                     .velocityTransfer(transfer ? std::optional{ballistic} : std::nullopt)
                     .controlAcceleration(128)
                     .build(transfer ? transferRevision : walkRevision);
    require(bool(built.model), "fixture model");
    return std::move(built.model);
}

struct Fixture {
    rgn_tests::TrackingResource memory;
    World world;
    std::unique_ptr<GroundMesh> mesh;
    const MovementState start, goal;
    const std::array<double, 1> walkTime{1}, transferTime{2};
    const std::array<MovementChoice, 2> choices{
        {{model(false), 16, walkTime}, {model(true), 16, transferTime}}};

    explicit Fixture(GroundFrame frame = {{}, GroundUpAxis::positiveY})
        : world(frame), start(world.state({6, upper.referenceY(), 4}, highSupport)),
          goal(world.state({6, lower.referenceY(), 4}, lowSupport)) {
        std::array<Triangle, 4> geometry;
        std::size_t index = 0;
        for (const auto& deck : {lower, upper}) {
            const auto a = *frame.toWorld({0, deck.top, 0}), b = *frame.toWorld({0, deck.top, 8});
            const auto c = *frame.toWorld({deck.xMax, deck.top, 8}),
                       d = *frame.toWorld({deck.xMax, deck.top, 0});
            geometry[index++] = {a, b, c};
            geometry[index++] = {a, c, d};
        }
        WorkBudget work(credits);
        auto result = RecastGroundBuilder().build(
            {geometry, frame, *Aabb::fromCorners({-1, -1, -1}, {17, 8, 9}), {22, 1}},
            {.5, .25, 1, .25, .25, 45, 1.3F, 12, 0, 0, 6, .0001},
            {1 << 20, 1 << 20, 4096},
            work,
            memory);
        require(result.status == GroundBuildStatus::built && result.mesh, "two real Ground layers");
        mesh = std::move(result.mesh);
    }
    NavigationBuild plan(bool transfer, std::string_view strategy, WorkBudget& work) {
        const NavigationSettings settings{std::string(strategy),
                                          searchLimits,
                                          checks,
                                          {16, 1 << 18, 1 << 18},
                                          {1e-7, 1e-7, 1e-7, step, 4096},
                                          1 << 16};
        auto configuration = NavigationConfigurationBuilder()
                                 .common(settings, {23, 1})
                                 .requestPolicy({})
                                 .resolve({24, 1}, 256);
        require(bool(configuration.configuration), "fixture profile");
        SearchRegistry registry;
        return NavigationBuilder()
            .body(body, world)
            .configuration(*configuration.configuration)
            .search(registry)
            .movements(std::span(choices).first(transfer ? 2U : 1U))
            .ground(*mesh, world, {2, .5}, sourceLimits)
            .build(start, goal, {25, 1}, work, memory);
    }
};

void separateDecks(Fixture& fixture) {
    const auto& mesh = *fixture.mesh;
    const auto start = *mesh.frame().toLocal(fixture.start.position);
    const auto goal = *mesh.frame().toLocal(fixture.goal.position);
    require(start.x == goal.x && start.z == goal.z && start.y > goal.y
                && fixture.start.support != fixture.goal.support,
            "overlapping projections keep exact height and support");
    std::optional<SearchState> low, high;
    for (std::uint32_t i = 0; i < mesh.polygons().size(); ++i) {
        const auto& polygon = mesh.polygons()[i];
        const bool bottom = polygon.center.y < upper.top;
        (bottom ? low : high) = SearchState{i};
        for (const auto& corner : mesh.corners().subspan(polygon.firstCorner, polygon.cornerCount))
            if (corner.neighbor)
                require((mesh.polygons()[*corner.neighbor].center.y < upper.top) == bottom,
                        "polygon edges keep the layers separate");
    }
    require(low && high, "both levels survive generation");
    GroundSearchSpace graph(mesh, static_cast<std::uint32_t>(low->value), {26, 1});
    WorkBudget work(credits);
    SearchRegistry registry;
    auto query =
        registry.create(searchAlgorithms::aStar, graph, *high, work, searchLimits, fixture.memory);
    require(query.query && query.query->advance(128).status == SearchStatus::noPath,
            "topological graph cannot descend between decks");

    const std::array anchors{fixture.start, fixture.goal};
    const auto source = buildGroundMovementSource(mesh,
                                                  fixture.world,
                                                  fixture.choices,
                                                  body,
                                                  {2, .5},
                                                  sourceLimits,
                                                  {27, 1},
                                                  work,
                                                  fixture.memory,
                                                  anchors);
    require(source.source && source.source->states()[0] == fixture.start
                && source.source->states()[1] == fixture.goal,
            "anchors retain exact positions and support identity");
    std::array<std::size_t, 2> samples{};
    for (const auto& state : source.source->states().subspan(2)) {
        require(state.support
                    && fixture.world.contact(*mesh.frame().toLocal(state.position))
                           == state.support,
                "each sampled state belongs to its actual deck");
        ++samples[state.support->value - 1];
    }
    require(samples[0] && samples[1], "physical states sampled on both decks");
}

void observeJourney(Fixture& fixture, NavigationPlan& plan) {
    auto execution = plan.execution({28, 1});
    require(bool(execution), "prepared route transfers to the existing authority");
    MovementObservation observed{body, fixture.world.revision(), 1, 0, fixture.start, {}};
    const auto frame = fixture.world.frame;
    const GroundFrame axes{{}, frame.up};
    struct Trace {
        Vec3 origin, delta, launch;
        double duration;
        bool flight;
    };
    std::optional<Trace> trace;
    bool airborne = false, landed = false;
    WorkBudget physical(credits);
    for (unsigned tick = 0; tick < 128 && execution->report().phase != ExecutionPhase::completed;
         ++tick) {
        const auto proposal = execution->propose(observed, step);
        require(proposal.command && physical.consume(1), "one bounded host effect per command");
        const auto& command = *proposal.command;
        const auto& candidate = command.candidate();
        const auto& request = candidate.request();
        require(command.before().version == observed.version
                    && candidate.sourceRevision() == observed.source,
                "commands bind the current physical observation and revision");
        if (command.kind() == MovementCommandKind::begin
            || command.kind() == MovementCommandKind::transition) {
            require(command.kind() == MovementCommandKind::begin
                        ? !observed.owner
                        : observed.owner == command.execution(),
                    "phase transition retains the active authority");
            require(observed.state == request.initial, "phase starts at the observed support");
            const auto origin = *frame.toLocal(observed.state.position);
            const auto destination = *frame.toLocal(request.terminal.position);
            observed.state.velocity =
                observed.state.velocity + candidate.program().initialVelocityChange;
            const bool flight = candidate.program().contact == MovementContact::takeoffAndLanding;
            trace = Trace{origin,
                          destination - origin,
                          *axes.toLocal(observed.state.velocity),
                          request.duration,
                          flight};
            if (flight) {
                require(trace->launch.y > 0, "upward impulse starts the descent arc");
                observed.state.support.reset();
            }
            observed.owner = command.execution();
        } else {
            require(command.kind() == MovementCommandKind::advance && trace
                        && observed.owner == command.execution(),
                    "one authority across the supported and airborne phases");
            // Independent closed-form integration from the observed launch.
            // Horizontal control integrates the rest-to-rest acceleration;
            // vertical motion integrates the uniform field until contact.
            const auto t = command.end();
            const auto u = t / trace->duration;
            const auto progress = u * u * (3 - 2 * u);
            const auto speed = 6 * u * (1 - u) / trace->duration;
            auto p = trace->origin + trace->delta * progress;
            auto v = trace->delta * speed;
            if (trace->flight) {
                p.y = trace->origin.y + trace->launch.y * t - .5 * acceleration * t * t;
                v.y = trace->launch.y - acceleration * t;
                require(p.y >= lower.referenceY()
                            && (p.x > upper.xMax + half || p.y >= upper.referenceY()),
                        "observed body never enters either deck");
                if (!command.phaseFinal() && p.y > upper.referenceY())
                    airborne = true;
            }
            observed.state.position = *frame.toWorld(p);
            observed.state.velocity = *axes.toWorld(v);
            if (command.phaseFinal()) {
                observed.state.support = fixture.world.contact(p);
                require(observed.state.support == request.terminal.support,
                        "physical support is derived from the integrated endpoint");
                if (trace->flight) {
                    require(v.y < 0 && observed.state.support == lowSupport,
                            "landing is a descending contact at the low deck");
                    landed = true;
                }
                observed.state.velocity =
                    observed.state.velocity + candidate.program().terminalVelocityChange;
            }
            observed.time += t - command.begin();
            if (command.final())
                observed.owner.reset();
        }
        ++observed.version;
        execution->acknowledge({command.execution(),
                                command.sequence(),
                                ExecutionReceiptStatus::applied,
                                {},
                                observed});
    }
    require(execution->report().phase == ExecutionPhase::completed && airborne && landed
                && !observed.owner && observed.state == fixture.goal && observed.time > 0,
            "observed launch, landing, and exact low destination under one authority");
}

void transfer(Fixture& fixture, std::string_view strategy) {
    WorkBudget blockedWork(credits), work(credits);
    auto blocked = fixture.plan(false, strategy, blockedWork);
    require(blocked.plan && blocked.plan->advance(128).search.status == SearchStatus::noPath
                && !blocked.plan->prepared(),
            "planar profile cannot reach the other deck");
    const auto throughDeck =
        prepareMovement(*fixture.choices.back().model,
                        {fixture.start, fixture.goal, body, fixture.transferTime.front()},
                        fixture.world,
                        checks,
                        blockedWork,
                        fixture.memory);
    require(throughDeck.status == MovementStatus::refused
                && throughDeck.refusal == MovementRefusal::capability && !throughDeck.candidate,
            "the transfer model cannot descend through the upper deck");
    auto built = fixture.plan(true, strategy, work);
    require(bool(built.plan), "transfer profile composes");
    const auto report = built.plan->advance(128);
    const auto* prepared = built.plan->prepared();
    require(report.phase == NavigationPhase::ready && prepared && prepared->phases().size() >= 2,
            "physically prepared route goes around the edge");
    require(prepared->cost() == report.search.cost, "prepared sequence retains the searched cost");
    std::size_t transfers = 0;
    for (const auto& phase : prepared->phases()) {
        const auto& r = phase.candidate.request();
        if (r.initial.support != r.terminal.support) {
            const auto landing = fixture.world.frame.toLocal(r.terminal.position);
            require(r.initial.support == highSupport && r.terminal.support == lowSupport && landing
                        && landing->x > upper.xMax + half
                        && phase.candidate.modelRevision() == transferRevision,
                    "only the host transfer can change the support");
            ++transfers;
        }
    }
    require(transfers == 1
                && prepared->phases().back().candidate.request().terminal == fixture.goal,
            "one descent and exact low destination");
    observeJourney(fixture, *built.plan);
    std::printf("Ground levels cost=%.9g work=%llu\n",
                report.search.cost,
                static_cast<unsigned long long>(work.used()));
}

void resources(Fixture& fixture) {
    WorkBudget noWork(0);
    const auto resident = fixture.memory.live;
    const auto spent = fixture.plan(true, searchAlgorithms::aStar, noWork);
    require(!spent.plan && spent.problem.issue == NavigationIssue::source
                && spent.problem.source == SearchSourceStatus::workLimit && noWork.exhausted()
                && fixture.memory.live == resident,
            "native source construction obeys the original work grant");
    WorkBudget work(credits);
    auto built = fixture.plan(true, searchAlgorithms::aStar, work);
    require(bool(built.plan), "staleness fixture");
    ++fixture.world.version.revision;
    const auto stale = built.plan->advance(128);
    require(stale.phase == NavigationPhase::failed && stale.problem.issue == NavigationIssue::stale
                && !built.plan->prepared(),
            "a new support revision cannot reuse the old physical graph");
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "frame") {
            Fixture fixture({{1024, -2048, 4096}, GroundUpAxis::negativeZ});
            separateDecks(fixture);
            transfer(fixture, searchAlgorithms::dijkstra);
        } else {
            Fixture fixture;
            if (category == "separation")
                separateDecks(fixture);
            else if (category == "transfer")
                transfer(fixture, searchAlgorithms::aStar);
            else if (category == "resources")
                resources(fixture);
            else
                return 2;
        }
        std::printf("PASS Ground %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Ground levels: %s\n", error.what());
        return 1;
    }
}
