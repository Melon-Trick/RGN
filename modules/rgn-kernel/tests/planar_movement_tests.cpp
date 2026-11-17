// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/coordination.h>
#include <rgn/navigation/navigation.h>
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
constexpr MovementBody body{81};
constexpr MovementSupport planeSupport{82};
constexpr SourceRevision slideRevision{83, 1}, arcRevision{83, 2};
constexpr double tolerance = 1e-7, step = .125;
constexpr std::uint64_t credits = 1000000;
constexpr MovementLimits motion{32, 64, 16, 2};
const MovementChecks checks{4096, tolerance, tolerance};
const GroundMovementLimits groundLimits{512, 1 << 18};

struct Rectangle {
    double left, right, bottom, top;
};
constexpr Rectangle arena{0, 18, 0, 14}, obstacle{6, 12, 3, 9};
constexpr Vec3 start{2, 0, 4}, goal{16, 0, 4};
constexpr Vec3 slim{.5, 0, .375}, wide{.5, 0, 1.625};

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

bool overlapsSegment(Vec3 from, Vec3 to, Rectangle rect) noexcept {
    // Intersect the two closed parameter intervals with [0, 1]. The result
    // includes start overlap and tangency. O(1) time and scratch per rectangle.
    double enter = 0, exit = 1;
    const auto clip = [&](double point, double delta, double low, double high) {
        if (delta == 0)
            return point >= low && point <= high;
        auto begin = (low - point) / delta, end = (high - point) / delta;
        if (begin > end)
            std::swap(begin, end);
        enter = std::max(enter, begin);
        exit = std::min(exit, end);
        return enter <= exit;
    };
    return clip(from.x, to.x - from.x, rect.left, rect.right)
           && clip(from.z, to.z - from.z, rect.bottom, rect.top);
}

struct PlanarHost final : GroundStateSampler, MovementWorld {
    Vec3 origin, halfExtent;
    SourceRevision version;
    MovementBody controlledBody;
    unsigned collisionRefusals{}, normalRefusals{};

    PlanarHost(Vec3 origin, Vec3 halfExtent, SourceRevision version, MovementBody controlled = body)
        : origin(origin), halfExtent(halfExtent), version(version), controlledBody(controlled) {}

    SourceRevision revision() const noexcept override {
        return version;
    }
    Vec3 gravity() const noexcept override {
        return {0, -8, 0};
    }
    Rectangle expandedObstacle() const noexcept {
        return {obstacle.left - halfExtent.x,
                obstacle.right + halfExtent.x,
                obstacle.bottom - halfExtent.z,
                obstacle.top + halfExtent.z};
    }
    bool free(Vec3 local) const noexcept {
        return local.y == 0 && local.x >= arena.left + halfExtent.x
               && local.x <= arena.right - halfExtent.x && local.z >= arena.bottom + halfExtent.z
               && local.z <= arena.top - halfExtent.z
               && !overlapsSegment(local, local, expandedObstacle());
    }
    MovementState at(Vec3 local) const noexcept {
        return {origin + local, {}, free(local) ? std::optional{planeSupport} : std::nullopt, 0};
    }
    MovementState sampleSlide(const MovementRequest& request, double elapsed) const {
        // Independent integration of the declared rest-to-rest control.
        const auto fraction = elapsed / request.duration;
        const auto displacement = request.terminal.position - request.initial.position;
        const auto position =
            request.initial.position + displacement * (fraction * fraction * (3 - 2 * fraction));
        const auto velocity = displacement * (6 * fraction * (1 - fraction) / request.duration);
        auto state = at(position - origin);
        require(state.support && velocity.y == 0, "observed body stays in the free plane");
        state.velocity = velocity;
        return state;
    }
    bool accepts(const MovementState& state) const noexcept {
        return state.support == planeSupport && state.hostState == 0 && state.velocity == Vec3{}
               && free(state.position - origin);
    }
    SearchSourceStatus sample(const GroundMesh&,
                              std::uint32_t,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        if (!context.work.consume(1))
            return SearchSourceStatus::workLimit;
        // Recast samples a raster surface. The physical host authors a 2D
        // state from its two tangent coordinates, without accepting an
        // arbitrary 3D anchor or using a raster height as a body pose.
        const auto state = at({local.x, 0, local.z});
        if (state.support && !sink.offer(state))
            return SearchSourceStatus::invalid;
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
        const auto& request = candidate.request();
        if (request.body.value != controlledBody.value || !accepts(request.initial)
            || !accepts(request.terminal))
            return answer(MovementStatus::refused, MovementRefusal::support);
        const auto swept = path.bounds(0, path.duration());
        if (swept.status != MovementStatus::ready)
            return answer(swept.status);
        if (!swept.bounds)
            return answer(MovementStatus::invalidInput);
        if (std::abs(swept.bounds->minimum().y - origin.y) > tolerance
            || std::abs(swept.bounds->maximum().y - origin.y) > tolerance) {
            ++normalRefusals;
            return answer(MovementStatus::refused, MovementRefusal::capability);
        }
        if (candidate.modelRevision() != slideRevision
            || candidate.program().contact != MovementContact::continuousSupport
            || candidate.program().initialVelocityChange != Vec3{}
            || candidate.program().terminalVelocityChange != Vec3{})
            return answer(MovementStatus::unsupported, MovementRefusal::capability);

        // The fixed-orientation, rest-to-rest cubic traces the whole segment.
        // The convex eroded arena contains it if both endpoints are inside.
        // Dilate the obstacle by the actual rectangular footprint, then test
        // that segment. O(1) for this obstacle, in addition to the model bounds.
        const auto from = request.initial.position - origin,
                   to = request.terminal.position - origin;
        if (overlapsSegment(from, to, expandedObstacle())) {
            ++collisionRefusals;
            return answer(MovementStatus::refused, MovementRefusal::collision);
        }
        return answer(MovementStatus::ready);
    }
};

std::shared_ptr<const MovementModel> model(std::optional<GravityTransfer> transfer = {}) {
    auto created = MovementBuilder()
                       .kinematics(motion, MovementMetric::gravityPlane)
                       .objective({1, 0, 0})
                       .contacts(transfer ? MovementContact::takeoffAndLanding
                                          : MovementContact::continuousSupport,
                                 EndpointSupport::required)
                       .velocityTransfer(transfer)
                       .controlAcceleration(72)
                       .build(transfer ? arcRevision : slideRevision);
    require(bool(created.model), "host model declaration");
    return std::move(created.model);
}

struct Fixture {
    rgn_tests::TrackingResource memory;
    std::unique_ptr<GroundMesh> mesh;
    std::shared_ptr<const MovementModel> slide = model();

    explicit Fixture(Vec3 origin = {}) {
        const std::array floor{
            Rectangle{arena.left, obstacle.left, arena.bottom, arena.top},
            Rectangle{obstacle.right, arena.right, arena.bottom, arena.top},
            Rectangle{obstacle.left, obstacle.right, arena.bottom, obstacle.bottom},
            Rectangle{obstacle.left, obstacle.right, obstacle.top, arena.top}};
        std::array<Triangle, floor.size() * 2> triangles;
        std::size_t index = 0;
        for (const auto& rect : floor) {
            const auto a = origin + Vec3{rect.left, 0, rect.bottom};
            const auto b = origin + Vec3{rect.left, 0, rect.top};
            const auto c = origin + Vec3{rect.right, 0, rect.top};
            const auto d = origin + Vec3{rect.right, 0, rect.bottom};
            triangles[index++] = {a, b, c};
            triangles[index++] = {a, c, d};
        }
        WorkBudget work(credits);
        auto generated =
            RecastGroundBuilder().build({triangles,
                                         {origin, GroundUpAxis::positiveY},
                                         *Aabb::fromCorners({-1, -1, -1}, {19, 2, 15}),
                                         {85, 1}},
                                        {.25, .25, 1, .25, 0, 45, 1.3F, 12, 0, 0, 6, .0001},
                                        {1 << 20, 1 << 20, 8192},
                                        work,
                                        memory);
        require(generated.status == GroundBuildStatus::built && generated.mesh,
                "native mesh of the 2D arena with a hole");
        mesh = std::move(generated.mesh);
    }

    NavigationBuild plan(PlanarHost& host,
                         MovementState from,
                         MovementState to,
                         WorkBudget& work,
                         std::string_view strategy,
                         GroundMovementLimits limits = groundLimits) {
        if (!host.accepts(from) || !host.accepts(to))
            return {{NavigationIssue::invalidInput}, {}};
        const NavigationSettings settings{std::string(strategy),
                                          {512, 4096, 1 << 20},
                                          checks,
                                          {32, 1 << 18, 1 << 18},
                                          {tolerance, tolerance, tolerance, step, 4096},
                                          1 << 16};
        const auto config = NavigationConfigurationBuilder()
                                .common(settings, {86, 1})
                                .requestPolicy({})
                                .resolve({86, 2}, 256);
        require(bool(config.configuration), "resolved planar configuration");
        const std::array<double, 1> durations{1};
        const std::array choices{MovementChoice{slide, 5, durations}};
        SearchRegistry registry;
        return NavigationBuilder()
            .body(host.controlledBody, host)
            .configuration(*config.configuration)
            .search(registry)
            .movements(choices)
            .ground(*mesh, host, {2, .5}, limits)
            .build(from, to, {86, 3}, work, memory);
    }
};

enum class Passage {
    lower,
    upper
};

double observe(Fixture& fixture, PlanarHost& host, Passage expected, std::string_view strategy) {
    WorkBudget work(credits);
    auto built = fixture.plan(host, host.at(start), host.at(goal), work, strategy);
    if (!built.plan)
        std::fprintf(stderr,
                     "plan issue=%d source=%d work=%llu\n",
                     static_cast<int>(built.problem.issue),
                     static_cast<int>(built.problem.source),
                     static_cast<unsigned long long>(work.used()));
    require(bool(built.plan), "planar navigation build");
    const auto report = built.plan->advance(512);
    require(report.search.status == SearchStatus::found && built.plan->prepared(),
            "physical route around the hole");
    auto execution = built.plan->execution({87, 1});
    require(bool(execution), "planar route has one execution authority");
    MovementObservation observed{body, host.revision(), 1, 0, host.at(start), {}};
    std::optional<Passage> actual;
    for (unsigned tick = 0; tick < 128 && execution->report().phase != ExecutionPhase::completed;
         ++tick) {
        const auto proposal = execution->propose(observed, step);
        require(bool(proposal.command), "planar command");
        const auto& command = *proposal.command;
        const auto& request = command.candidate().request();
        require(request.body.value == body.value && command.before().version == observed.version
                    && command.candidate().sourceRevision() == observed.source,
                "the authority binds each command to the observed body");
        if (command.kind() == MovementCommandKind::begin
            || command.kind() == MovementCommandKind::transition) {
            require(observed.state == request.initial
                        && (command.kind() == MovementCommandKind::begin
                                ? !observed.owner
                                : observed.owner == command.execution()),
                    "every planar phase begins at the last observed state");
            observed.owner = command.execution();
        } else {
            require(command.kind() == MovementCommandKind::advance
                        && observed.owner == command.execution(),
                    "same owner during movement");
            observed.state = host.sampleSlide(request, command.end());
            const auto local = observed.state.position - host.origin;
            if (local.x >= obstacle.left && local.x <= obstacle.right) {
                const auto passage = local.z < obstacle.bottom ? Passage::lower : Passage::upper;
                require(!actual || actual == passage, "one side of the obstacle per crossing");
                actual = passage;
            }
            observed.time += command.end() - command.begin();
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
                && observed.state == host.at(goal) && actual == expected,
            "arrival observed with the expected planar detour");
    require(host.collisionRefusals > 0, "blocked shortcuts were actually checked");
    return observed.time;
}

void normalConstraint(Fixture& fixture, PlanarHost& host) {
    WorkBudget work(credits);
    auto outside = host.at(start);
    outside.position.y += .125;
    auto rejected = fixture.plan(host, outside, outside, work, searchAlgorithms::aStar);
    require(rejected.problem.issue == NavigationIssue::invalidInput && !rejected.plan
                && work.used() == 0,
            "an off-plane trivial request is refused before search");

    const auto arc = model(GravityTransfer{{0, 16}, {-16, 0}, {0, 16}, {0, 16}});
    const auto result = prepareMovement(
        *arc, {host.at(start), host.at(goal), body, 2}, host, checks, work, fixture.memory);
    require(result.status == MovementStatus::refused
                && result.refusal == MovementRefusal::capability && !result.candidate
                && host.normalRefusals == 1,
            "a swept excursion between two in-plane endpoints is refused");
}

void resources(Fixture& fixture, PlanarHost& host) {
    WorkBudget setup(credits);
    const auto from = host.at(start), to = host.at(goal);
    auto limited = fixture.plan(host, from, to, setup, searchAlgorithms::aStar, {2, 1 << 18});
    require(limited.problem.source == SearchSourceStatus::stateLimit && !limited.plan,
            "Ground generation reports its state limit explicitly");

    WorkBudget measured(credits);
    auto baseline = fixture.plan(host, from, to, measured, searchAlgorithms::aStar);
    require(bool(baseline.plan), "measure one bounded build for this fixture");
    WorkBudget shortSearch(measured.used() + 8);
    auto built = fixture.plan(host, from, to, shortSearch, searchAlgorithms::aStar);
    require(bool(built.plan), "grant reaches the search phase");
    const auto refused = built.plan->advance(512);
    require(refused.search.status == SearchStatus::workLimit && shortSearch.exhausted()
                && !built.plan->prepared(),
            "exhausted physical search never publishes noPath");
}

struct Links final : MovementLinkSink {
    std::vector<SearchAction> ready;
    bool blockedGoal{}, stop{};
    PlanarHost* revise{};
    std::size_t seen{};

    bool offer(const MovementTransition& transition,
               const MovementPreparation& preparation) override {
        ++seen;
        if (preparation.candidate)
            ready.push_back(transition.action);
        if (transition.target == SearchState{2} && preparation.status == MovementStatus::refused
            && preparation.refusal == MovementRefusal::collision)
            blockedGoal = true;
        if (revise)
            ++revise->version.revision;
        return !stop;
    }
};

void inspectLinks(Fixture& fixture, PlanarHost& host, std::string_view category) {
    WorkBudget work(credits);
    const std::array anchors{host.at(start), host.at({2, 0, 6}), host.at(goal)};
    constexpr std::array durations{2.0};
    const std::array choices{MovementChoice{fixture.slide, (goal - start).length(), durations}};
    auto generated = buildGroundMovementSource(*fixture.mesh,
                                               host,
                                               choices,
                                               host.controlledBody,
                                               {2, .5},
                                               groundLimits,
                                               {94, 1},
                                               work,
                                               fixture.memory,
                                               anchors);
    require(generated.status == SearchSourceStatus::ready && generated.source,
            "Ground source samples model offers and exact test anchors");
    MovementSearchSpace space(*generated.source, host, {2}, checks, {94, 2});
    WorkContext context{work, fixture.memory};
    Links links;
    if (category == "links-stop") {
        links.stop = true;
        const auto stopped = space.inspectLinks({0}, links, context);
        require(stopped.status == SearchSourceStatus::ready && stopped.stopped && links.seen == 1,
                "explicit stop is a prefix, not a complete visit");
        links.stop = false;
        const auto complete = space.inspectLinks({0}, links, context);
        require(complete.status == SearchSourceStatus::ready && !complete.stopped && links.seen > 2,
                "the same view and cumulative grant can be used again");
    } else if (category == "links-limits") {
        WorkBudget zero(0);
        WorkContext limited{zero, fixture.memory};
        require(space.inspectLinks({0}, links, limited).status == SearchSourceStatus::workLimit
                    && links.seen == 0,
                "exhausted inspection does not call the visitor");
        links.revise = &host;
        links.stop = true;
        const auto stale = space.inspectLinks({0}, links, context);
        require(stale.status == SearchSourceStatus::stale && links.seen == 1,
                "world revision takes precedence over a visitor stop");
    } else {
        struct Arcs final : SearchTransitionSink {
            std::vector<SearchAction> actions;
            bool reachableAnchor{};
            bool offer(const SearchTransition& transition) override {
                actions.push_back(transition.action);
                reachableAnchor |= transition.target == SearchState{1};
                return true;
            }
        } arcs;
        const auto complete = space.inspectLinks({0}, links, context);
        require(complete.status == SearchSourceStatus::ready && !complete.stopped
                    && links.blockedGoal,
                "the proposed shortcut through the obstacle shows its physical refusal");
        require(space.expand({0}, arcs, context) == SearchSourceStatus::ready
                    && arcs.reachableAnchor && arcs.actions == links.ready,
                "the links admitted by inspection are exactly the arcs exposed to search");
    }
}

void planarCrossing(Fixture& fixture, PlanarHost& first, std::string_view scenario) {
    constexpr std::array starts{Vec3{2, 0, 1}, Vec3{.625, 0, 3}};
    constexpr std::array ends{Vec3{2, 0, 5}, Vec3{3.375, 0, 3}};
    constexpr double duration = 1;
    constexpr CoordinationLimits limits{2, 2, 1 << 16, 12};
    PlanarHost second(first.origin, first.halfExtent, first.revision(), MovementBody{89});
    const std::array hosts{&first, &second};
    std::array observations{
        MovementObservation{first.controlledBody, first.revision(), 1, 0, first.at(starts[0]), {}},
        MovementObservation{
            second.controlledBody, second.revision(), 1, 0, second.at(starts[1]), {}}};
    WorkBudget setup(credits);
    SourceRevision authority{90, 0};
    const auto phase = [&](const std::array<Vec3, 2>& destinations, MovementStatus expected) {
        std::array<std::optional<MovementExecution>, 2> owners;
        std::array<std::optional<MovementCommand>, 2> commands;
        ++authority.revision;
        for (std::size_t i = 0; i < hosts.size(); ++i) {
            auto& host = *hosts[i];
            const auto& observation = observations[i];
            const auto candidate = prepareMovement(
                *fixture.slide,
                {observation.state, host.at(destinations[i]), observation.body, duration},
                host,
                checks,
                setup,
                fixture.memory);
            require(candidate.candidate.has_value(), "each planar phase fits its footprint");
            owners[i].emplace(
                fixture.slide,
                *candidate.candidate,
                host,
                MovementExecutionSettings{tolerance, tolerance, tolerance, step, 4096},
                SourceRevision{authority.identity + i, authority.revision},
                setup,
                fixture.memory);
            commands[i] = owners[i]->propose(observation, step).command;
            require(commands[i] && commands[i]->kind() == MovementCommandKind::begin,
                    "each body stages its own begin command");
        }
        const auto neighbor = [&](std::size_t index) {
            const auto& observation = observations[index];
            const auto position = observation.state.position;
            const auto extent = hosts[index]->halfExtent;
            return NeighborObservation{observation,
                                       *Aabb::fromCorners(position - extent, position + extent),
                                       NeighborKnowledge::linearVelocity,
                                       {}};
        };
        const std::array neighbors{neighbor(0), neighbor(1)};
        const auto snapshot = NeighborPopulationBuilder().observations(neighbors).build(
            {{92, authority.revision},
             {93, 1},
             observations[0].time,
             observations[0].time,
             Aabb::fromCorners(first.origin - Vec3{32, 32, 32}, first.origin + Vec3{32, 32, 32})},
            {2, 2, 1 << 16},
            setup,
            fixture.memory);
        require(bool(snapshot.source), "shared complete observation of the two footprints");
        // The actor limit encloses both rectangular footprints, including
        // the outward rounding in the certificate's radius calculation.
        const auto population = AvoidancePopulation::prepare(
            snapshot.source, {duration, 8, .75, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9}, setup);
        require(bool(population.population), "current planar population");
        const std::array members{CoordinatedStart{0, *commands[0], tolerance, {}},
                                 CoordinatedStart{1, *commands[1], tolerance, {}}};
        WorkBudget proof(expected == MovementStatus::workLimit ? 0 : credits);
        WorkContext context{proof, fixture.memory};
        const auto report =
            verifyCoordinatedStarts(*population.population, members, limits, context);
        require(report.status == expected && !observations[0].owner && !observations[1].owner
                    && (expected != MovementStatus::unsupported
                        || report.refusal == MovementRefusal::coverage),
                "proof rejects collision or exhausted work before either authority is applied");
        if (expected != MovementStatus::ready)
            return;

        // Apply both checked begins and acknowledge both observations at each
        // clock tick. The host integrates the same declared cubic in its plane.
        const auto ticks = static_cast<unsigned>(duration / step);
        for (unsigned tick = 0; tick <= ticks; ++tick) {
            for (std::size_t i = 0; i < hosts.size(); ++i) {
                auto& observed = observations[i];
                const auto& command = *commands[i];
                const auto& request = command.candidate().request();
                require(command.before().version == observed.version
                            && request.body.value == observed.body.value,
                        "receipt follows the correct current body and authority");
                if (tick == 0) {
                    observed.owner = command.execution();
                } else {
                    require(command.kind() == MovementCommandKind::advance
                                && observed.owner == command.execution(),
                            "advance under the same authority");
                    observed.state = hosts[i]->sampleSlide(request, command.end());
                    observed.time += command.end() - command.begin();
                    if (command.final())
                        observed.owner.reset();
                }
                ++observed.version;
                owners[i]->acknowledge({command.execution(),
                                        command.sequence(),
                                        ExecutionReceiptStatus::applied,
                                        {},
                                        observed});
            }
            require(observations[0].time == observations[1].time,
                    "shared phase clock includes the waiting body");
            const auto delta = observations[0].state.position - observations[1].state.position;
            const auto combinedExtent = first.halfExtent + second.halfExtent;
            require(std::abs(delta.x) > combinedExtent.x || std::abs(delta.z) > combinedExtent.z,
                    "the two observed footprints stay disjoint");
            if (tick != ticks)
                for (std::size_t i = 0; i < hosts.size(); ++i) {
                    commands[i] = owners[i]->propose(observations[i], step).command;
                    require(commands[i].has_value(), "next planar command follows both receipts");
                }
        }
        for (std::size_t i = 0; i < hosts.size(); ++i)
            require(owners[i]->report().phase == ExecutionPhase::completed && !observations[i].owner
                        && observations[i].state == hosts[i]->at(destinations[i]),
                    "each phase finishes at the observed endpoint with its authority released");
    };

    if (scenario == "crossing-conflict")
        phase(ends, MovementStatus::unsupported);
    else if (scenario == "crossing-resources")
        phase({ends[0], starts[1]}, MovementStatus::workLimit);
    else {
        phase({ends[0], starts[1]}, MovementStatus::ready);
        phase(ends, MovementStatus::ready);
        require(observations[0].time == 2 * duration, "both bodies reach their original goals");
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    try {
        const std::string_view category = argv[1];
        const Vec3 origin = category == "frame" ? Vec3{1024, -2048, 4096} : Vec3{};
        Fixture fixture(origin);
        PlanarHost host(origin, slim, {88, 1});
        if (category == "route") {
            observe(fixture, host, Passage::lower, searchAlgorithms::aStar);
        } else if (category == "dimensions") {
            PlanarHost larger(origin, wide, {88, 2});
            const auto shortRoute = observe(fixture, host, Passage::lower, searchAlgorithms::aStar);
            const auto longRoute =
                observe(fixture, larger, Passage::upper, searchAlgorithms::aStar);
            require(longRoute > shortRoute, "only the larger body must take the longer route");
        } else if (category == "plane") {
            normalConstraint(fixture, host);
        } else if (category == "frame") {
            observe(fixture, host, Passage::lower, searchAlgorithms::dijkstra);
            normalConstraint(fixture, host);
        } else if (category == "resources") {
            resources(fixture, host);
        } else if (category == "links-geometry" || category == "links-stop"
                   || category == "links-limits") {
            inspectLinks(fixture, host, category);
        } else if (category == "crossing-ordered" || category == "crossing-conflict"
                   || category == "crossing-resources") {
            planarCrossing(fixture, host, category);
        } else {
            return 2;
        }
        std::printf("PASS planar movement %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Planar movement: %s\n", error.what());
        return 1;
    }
}
