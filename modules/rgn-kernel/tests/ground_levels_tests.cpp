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
#include <vector>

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
constexpr MovementLimits groundLimits{64, 128, 16, 2};
constexpr GravityTransfer ballistic{{0, 16}, {-16, 0}, {0, 16}, {0, 16}};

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

std::optional<Aabb> localBounds(const GroundFrame& frame, const Aabb& box) {
    const auto a = frame.toLocal(box.minimum()), b = frame.toLocal(box.maximum());
    if (!a || !b)
        return {};
    // The supported ground axes are signed permutations. Transforming both
    // extrema and reordering components gives the exact local box in O(1).
    return Aabb::fromCorners({std::min(a->x, b->x), std::min(a->y, b->y), std::min(a->z, b->z)},
                             {std::max(a->x, b->x), std::max(a->y, b->y), std::max(a->z, b->z)});
}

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
        const auto midBounds = localBounds(frame, *middle.bounds);
        const auto exitBounds = localBounds(frame, *lastHalf.bounds);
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
};

std::shared_ptr<const MovementModel> model(SourceRevision revision,
                                           MovementLimits limits,
                                           MovementMetric metric,
                                           std::optional<GravityTransfer> transfer = {}) {
    auto built = MovementBuilder()
                     .kinematics(limits, metric)
                     .objective({1, transfer ? 4. : 0., 0})
                     .contacts(transfer ? MovementContact::takeoffAndLanding
                                        : MovementContact::continuousSupport,
                               EndpointSupport::required)
                     .velocityTransfer(transfer)
                     .controlAcceleration(128)
                     .build(revision);
    require(bool(built.model), "fixture model");
    return std::move(built.model);
}

template <class Host>
NavigationBuild planGround(Host& world,
                           const GroundMesh& mesh,
                           std::span<const MovementChoice> choices,
                           MovementState start,
                           MovementState goal,
                           std::string_view strategy,
                           WorkBudget& work,
                           std::pmr::memory_resource& memory) {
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
        .movements(choices)
        .ground(mesh, world, {2, .5}, sourceLimits)
        .build(start, goal, {25, 1}, work, memory);
}

struct Fixture {
    rgn_tests::TrackingResource memory;
    World world;
    std::unique_ptr<GroundMesh> mesh;
    const MovementState start, goal;
    const std::array<double, 1> walkTime{1}, transferTime{2};
    const std::array<MovementChoice, 2> choices{
        {{model(walkRevision, groundLimits, MovementMetric::gravityPlane), 16, walkTime},
         {model(transferRevision, groundLimits, MovementMetric::gravityPlane, ballistic),
          16,
          transferTime}}};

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
        return planGround(world,
                          *mesh,
                          std::span(choices).first(transfer ? 2U : 1U),
                          start,
                          goal,
                          strategy,
                          work,
                          memory);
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

template <class Host, class Check>
void observeJourney(
    Host& world, MovementState start, MovementState goal, NavigationPlan& plan, Check&& check) {
    auto execution = plan.execution({28, 1});
    require(bool(execution), "prepared route transfers to the existing authority");
    MovementObservation observed{body, world.revision(), 1, 0, start, {}};
    const auto frame = world.frame;
    const GroundFrame axes{{}, frame.up};
    struct Trace {
        Vec3 origin, delta, launch;
        double duration;
        bool flight;
    };
    std::optional<Trace> trace;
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
            }
            check(p, v, trace->flight, command.phaseFinal());
            observed.state.position = *frame.toWorld(p);
            observed.state.velocity = *axes.toWorld(v);
            if (command.phaseFinal()) {
                observed.state.support = world.contact(p);
                require(observed.state.support == request.terminal.support,
                        "physical support is derived from the integrated endpoint");
                if (trace->flight)
                    require(v.y < 0, "landing is a descending contact");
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
    require(execution->report().phase == ExecutionPhase::completed && !observed.owner
                && observed.state == goal && observed.time > 0,
            "observed exact destination under one authority");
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
    bool airborne = false, landed = false;
    observeJourney(fixture.world,
                   fixture.start,
                   fixture.goal,
                   *built.plan,
                   [&](Vec3 p, Vec3, bool flight, bool terminal) {
                       if (!flight)
                           return;
                       require(p.y >= lower.referenceY()
                                   && (p.x > upper.xMax + half || p.y >= upper.referenceY()),
                               "observed body never enters either deck");
                       airborne |= !terminal && p.y > upper.referenceY();
                       landed |= terminal && fixture.world.contact(p) == lowSupport;
                   });
    require(airborne && landed, "observed launch and reception on the low deck");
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

struct Surface {
    MovementSupport support;
    double firstX, lastX, base, grade;

    double height(double x) const noexcept {
        return base + x * grade;
    }
    double referenceY(double x) const noexcept {
        return height(x + half) + half;
    }
    bool containsFootprint(Vec3 p) const noexcept {
        return p.x >= firstX + half && p.x <= lastX - half && p.z >= half && p.z <= 8 - half;
    }
};
constexpr Surface rampSurface{lowSupport, 0, 12, 0, .5};
constexpr double rampShutterX = 6;
constexpr Surface stepLow{lowSupport, 0, 8, 0, 0}, stepHigh{highSupport, 8, 16, 1, 0};
constexpr SourceRevision rampWide{54, 1}, rampNarrow{54, 2}, weakStep{54, 3};

struct ReliefWorld final : MovementWorld, GroundStateSampler {
    const GroundFrame frame;
    std::span<const Surface> surfaces;
    SourceRevision version;
    bool rampClosed{};
    std::size_t collisions{};

    ReliefWorld(GroundFrame frame, std::span<const Surface> surfaces, SourceRevision version)
        : frame(frame), surfaces(surfaces), version(version) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    Vec3 gravity() const noexcept override {
        return *GroundFrame({}, frame.up).toWorld({0, -acceleration, 0});
    }
    MovementState state(const Surface& surface, double x) const noexcept {
        return {*frame.toWorld({x, surface.referenceY(x), 4}), {}, surface.support, 0};
    }
    std::optional<MovementSupport> contact(Vec3 p) const noexcept {
        for (const auto& surface : surfaces)
            if (surface.containsFootprint(p) && p.y == surface.referenceY(p.x))
                return surface.support;
        return {};
    }
    SearchSourceStatus sample(const GroundMesh&,
                              std::uint32_t,
                              Vec3 p,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        for (const auto& surface : surfaces) {
            if (!context.work.consume(1))
                return SearchSourceStatus::workLimit;
            const auto height = surface.referenceY(p.x);
            if (!surface.containsFootprint(p) || std::abs(height - p.y) > .5)
                continue;
            p.y = height;
            const auto point = frame.toWorld(p);
            return point && sink.offer({*point, {}, surface.support, 0})
                       ? SearchSourceStatus::ready
                       : SearchSourceStatus::invalid;
        }
        return SearchSourceStatus::ready;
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
        const auto& a = candidate.request().initial;
        const auto& b = candidate.request().terminal;
        const auto from = frame.toLocal(a.position), to = frame.toLocal(b.position);
        if (candidate.request().body.value != body.value || a.hostState != 0 || b.hostState != 0)
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        if (!from || !to)
            return answer(MovementStatus::numericRange);
        if (!a.support || !b.support || contact(*from) != a.support || contact(*to) != b.support)
            return answer(MovementStatus::refused, MovementRefusal::support);
        if (a.velocity != Vec3{} || b.velocity != Vec3{})
            return answer(MovementStatus::refused, MovementRefusal::velocity);
        const auto revision = candidate.modelRevision();
        const auto mode = candidate.program().contact;
        if (mode == MovementContact::continuousSupport
            && (revision == walkRevision || revision == rampWide || revision == rampNarrow)) {
            if (rampClosed && std::min(from->x, to->x) - half <= rampShutterX
                && std::max(from->x, to->x) + half >= rampShutterX) {
                // The rest-to-rest chord sweeps this whole x interval. The
                // shutter covers the ramp width, so no z detour can clear it.
                ++collisions;
                return answer(MovementStatus::refused, MovementRefusal::collision);
            }
            // The supported reference region of each fixture surface is affine
            // and convex. Every point of the rest-to-rest segment preserves it.
            return a.support == b.support
                       ? answer(MovementStatus::ready)
                       : answer(MovementStatus::refused, MovementRefusal::support);
        }
        if (surfaces.size() != 2 || mode != MovementContact::takeoffAndLanding
            || (revision != transferRevision && revision != weakStep) || a.support != lowSupport
            || b.support != highSupport)
            return answer(MovementStatus::refused, MovementRefusal::capability);
        const auto split = path.duration() / 4;
        const auto beforeRiser = path.bounds(0, split);
        const auto overRiser = path.bounds(split, split);
        if (beforeRiser.status != MovementStatus::ready)
            return answer(beforeRiser.status);
        if (overRiser.status != MovementStatus::ready)
            return answer(overRiser.status);
        if (!beforeRiser.bounds || !overRiser.bounds)
            return answer(MovementStatus::invalidInput);
        const auto before = localBounds(frame, *beforeRiser.bounds);
        const auto over = localBounds(frame, *overRiser.bounds);
        if (!before || !over)
            return answer(MovementStatus::numericRange);
        // Before the split the box stays on the low side. Concavity keeps
        // its bottom over the upper plane from the split to touchdown.
        // Two bounds calls and O(1) local time/scratch for this one riser.
        if (before->maximum().x >= stepHigh.firstX - half
            || over->minimum().y < stepHigh.referenceY(to->x))
            return answer(MovementStatus::refused, MovementRefusal::capability);
        return answer(MovementStatus::ready);
    }
};

GroundBuildResult reliefMesh(const ReliefWorld& world,
                             float slope,
                             double climb,
                             SourceRevision revision,
                             std::pmr::memory_resource& memory) {
    std::array<Triangle, 4> faces;
    std::size_t count = 0;
    for (const auto& s : world.surfaces) {
        const auto left = s.height(s.firstX), right = s.height(s.lastX);
        const auto a = *world.frame.toWorld({s.firstX, left, 0});
        const auto b = *world.frame.toWorld({s.firstX, left, 8});
        const auto c = *world.frame.toWorld({s.lastX, right, 8});
        const auto d = *world.frame.toWorld({s.lastX, right, 0});
        faces[count++] = {a, b, c};
        faces[count++] = {a, c, d};
    }
    WorkBudget work(credits);
    return RecastGroundBuilder().build({std::span(faces).first(count),
                                        world.frame,
                                        *Aabb::fromCorners({-1, -1, -1}, {17, 8, 9}),
                                        revision},
                                       {.5, .25, 1, .25, climb, slope, 1.3F, 12, 0, 0, 6, .0001},
                                       {1 << 20, 1 << 20, 4096},
                                       work,
                                       memory);
}

struct ReliefSample {
    Vec3 position, velocity;
    bool terminal;
    bool operator==(const ReliefSample&) const noexcept = default;
};
using ReliefTrace = std::vector<ReliefSample>;

std::array<ReliefTrace, 2> ramp(GroundFrame frame) {
    rgn_tests::TrackingResource memory;
    ReliefWorld world(frame, std::span(&rampSurface, 1), {51, 1});
    const auto excluded = reliefMesh(world, 15, .5, {53, 1}, memory);
    auto accepted = reliefMesh(world, 45, .5, {53, 2}, memory);
    require(excluded.status == GroundBuildStatus::empty && accepted.mesh,
            "provider slope threshold is independent of the movement profile");
    const auto start = world.state(rampSurface, 2), goal = world.state(rampSurface, 10);
    constexpr std::array<double, 1> times{1};
    auto limits = groundLimits;
    const std::array wide{
        MovementChoice{model(rampWide, limits, MovementMetric::spatial), 16, times}};
    limits.maximumRange = 8.25;
    const std::array narrow{
        MovementChoice{model(rampNarrow, limits, MovementMetric::spatial), 16, times}};
    WorkBudget proof(credits);
    const auto refused = prepareMovement(
        *narrow.front().model, {start, goal, body, times.front()}, world, checks, proof, memory);
    require(refused.status == MovementStatus::refused && refused.refusal == MovementRefusal::range,
            "spatial range includes the ramp rise");
    std::array<ReliefTrace, 2> observations;
    for (bool restricted : {false, true}) {
        WorkBudget work(credits);
        auto built = planGround(world,
                                *accepted.mesh,
                                restricted ? narrow : wide,
                                start,
                                goal,
                                searchAlgorithms::aStar,
                                work,
                                memory);
        require(built.plan && built.plan->advance(128).phase == NavigationPhase::ready
                    && built.plan->prepared()
                    && built.plan->prepared()->phases().size() == (restricted ? 2 : 1),
                "the same mesh yields one or two phases according to spatial range");
        auto& trace = observations[restricted];
        observeJourney(
            world, start, goal, *built.plan, [&](Vec3 p, Vec3 v, bool flight, bool terminal) {
                require(!flight
                            && std::abs(p.y - rampSurface.referenceY(p.x))
                                   <= checks.positionTolerance
                            && std::abs(v.y - rampSurface.grade * v.x) <= checks.velocityTolerance,
                        "observed pose and velocity follow the affine contact");
                trace.push_back({p, v, terminal});
            });
    }
    ReliefWorld closed(frame, std::span(&rampSurface, 1), {51, 2});
    closed.rampClosed = true;
    WorkBudget closureWork(credits);
    auto blocked = planGround(
        closed, *accepted.mesh, wide, start, goal, searchAlgorithms::aStar, closureWork, memory);
    require(blocked.plan && blocked.plan->advance(128).search.status == SearchStatus::noPath
                && !blocked.plan->prepared() && closed.collisions > 0,
            "a physical shutter closes the ramp despite unchanged mesh and valid anchors");
    return observations;
}

SearchStatus topologyAcrossStep(const GroundMesh& mesh, std::pmr::memory_resource& memory) {
    const auto polygons = mesh.polygons();
    const auto extremes =
        std::minmax_element(polygons.begin(), polygons.end(), [](const auto& a, const auto& b) {
            return a.center.x < b.center.x;
        });
    require(extremes.first->center.x < stepHigh.firstX
                && extremes.second->center.x > stepHigh.firstX,
            "topology represents both sides of the step");
    GroundSearchSpace graph(
        mesh, static_cast<std::uint32_t>(extremes.second - polygons.begin()), {55, 1});
    SearchRegistry registry;
    WorkBudget work(credits);
    auto search = registry.create(searchAlgorithms::aStar,
                                  graph,
                                  {static_cast<std::uint64_t>(extremes.first - polygons.begin())},
                                  work,
                                  searchLimits,
                                  memory);
    require(bool(search.query), "step topology query");
    return search.query->advance(128).status;
}

ReliefTrace rise(GroundFrame frame) {
    rgn_tests::TrackingResource memory;
    const std::array surfaces{stepLow, stepHigh};
    ReliefWorld world(frame, surfaces, {52, 1});
    auto disconnected = reliefMesh(world, 45, .25, {53, 3}, memory);
    auto connected = reliefMesh(world, 45, 1.25, {53, 4}, memory);
    require(disconnected.mesh && connected.mesh
                && topologyAcrossStep(*disconnected.mesh, memory) == SearchStatus::noPath
                && topologyAcrossStep(*connected.mesh, memory) == SearchStatus::found,
            "provider climb changes topological connectivity");
    const auto start = world.state(stepLow, 6), goal = world.state(stepHigh, 10);
    constexpr std::array<double, 1> walkTime{1}, transferTime{2};
    const MovementChoice planar{
        model(walkRevision, groundLimits, MovementMetric::gravityPlane), 16, walkTime};
    auto reduced = ballistic;
    reduced.departureVelocity.maximum = 8;
    reduced.initialChange.maximum = 8;
    const std::array weak{
        planar,
        MovementChoice{model(weakStep, groundLimits, MovementMetric::gravityPlane, reduced),
                       16,
                       transferTime}};
    const std::array full{
        planar,
        MovementChoice{
            model(transferRevision, groundLimits, MovementMetric::gravityPlane, ballistic),
            16,
            transferTime}};
    WorkBudget proof(credits);
    const auto limited = prepareMovement(*weak.back().model,
                                         {start, goal, body, transferTime.front()},
                                         world,
                                         checks,
                                         proof,
                                         memory);
    require(limited.status == MovementStatus::refused && limited.refusal == MovementRefusal::launch,
            "transfer profile checks launch speed independently of climb");
    for (const auto choices :
         {std::span<const MovementChoice>(weak).first(1), std::span<const MovementChoice>(weak)}) {
        WorkBudget work(credits);
        auto built = planGround(
            world, *connected.mesh, choices, start, goal, searchAlgorithms::aStar, work, memory);
        require(built.plan && built.plan->advance(128).search.status == SearchStatus::noPath
                    && !built.plan->prepared(),
                "connected mesh alone cannot authorize the step");
    }
    WorkBudget work(credits);
    auto built = planGround(
        world, *connected.mesh, full, start, goal, searchAlgorithms::aStar, work, memory);
    require(built.plan && built.plan->advance(128).phase == NavigationPhase::ready
                && built.plan->prepared() && built.plan->prepared()->phases().size() == 1,
            "full transfer admits one physical rise");
    bool rose = false;
    ReliefTrace observations;
    observeJourney(
        world, start, goal, *built.plan, [&](Vec3 p, Vec3 v, bool flight, bool terminal) {
            require(flight && p.y >= stepLow.referenceY(p.x)
                        && (p.x <= stepHigh.firstX - half || p.y >= stepHigh.referenceY(p.x)),
                    "observed body clears the riser");
            rose |= !terminal && p.y > stepHigh.referenceY(p.x);
            observations.push_back({p, v, terminal});
        });
    require(rose, "observed ascent and high support after reception");
    return observations;
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "relief") {
            const GroundFrame reference{{}, GroundUpAxis::positiveY};
            const GroundFrame transformed{{128, -32, 64}, GroundUpAxis::negativeZ};
            const auto rampReference = ramp(reference);
            const auto rampTransformed = ramp(transformed);
            require(rampReference == rampTransformed,
                    "both ramp routes preserve local observations");
            const auto riseReference = rise(reference);
            const auto riseTransformed = rise(transformed);
            require(riseReference == riseTransformed,
                    "step transfer preserves the local physical trace");
        } else if (category == "frame") {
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
