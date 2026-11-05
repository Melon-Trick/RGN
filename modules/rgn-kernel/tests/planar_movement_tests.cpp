// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>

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
    unsigned collisionRefusals{}, normalRefusals{};

    PlanarHost(Vec3 origin, Vec3 halfExtent, SourceRevision version)
        : origin(origin), halfExtent(halfExtent), version(version) {}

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
        if (request.body.value != body.value || !accepts(request.initial)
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
            .body(body, host)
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
            // Independent integration of the declared rest-to-rest control.
            const auto fraction = command.end() / request.duration;
            const auto delta = request.terminal.position - request.initial.position;
            const auto position =
                request.initial.position + delta * (fraction * fraction * (3 - 2 * fraction));
            const auto velocity = delta * (6 * fraction * (1 - fraction) / request.duration);
            const auto local = position - host.origin;
            require(host.free(local) && velocity.y == 0, "observed body stays in the free plane");
            if (local.x >= obstacle.left && local.x <= obstacle.right) {
                const auto passage = local.z < obstacle.bottom ? Passage::lower : Passage::upper;
                require(!actual || actual == passage, "one side of the obstacle per crossing");
                actual = passage;
            }
            observed.state = host.at(local);
            observed.state.velocity = velocity;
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
