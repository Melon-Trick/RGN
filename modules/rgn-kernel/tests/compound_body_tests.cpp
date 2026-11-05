// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
constexpr MovementBody body{1};
constexpr std::uint64_t credits = 10000;
constexpr MovementSupport floorSupport{1};
const MovementChecks checks{4096, 1e-7, 1e-7};
const std::array<Aabb, 2> localParts{*Aabb::fromCorners({-.25, -.25, -.25}, {.25, .25, .25}),
                                     *Aabb::fromCorners({-.25, -.25, 1.25}, {.25, .25, 1.75})};

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

struct FixtureWorld final : MovementWorld {
    SourceRevision version{1, 1};
    std::array<Aabb, 2> parts = localParts;
    std::size_t partCount{1};
    std::optional<Aabb> obstacle;
    MovementCoverage coverage{MovementCoverage::wholeMovement};
    bool ground;
    explicit FixtureWorld(bool ground) : ground(ground) {}

    SourceRevision revision() const noexcept override {
        return version;
    }
    Vec3 gravity() const noexcept override {
        return {0, -10, 0};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& path,
                               WorkContext& context) override {
        const auto answer = [&](MovementStatus status,
                                MovementRefusal refusal = MovementRefusal::none) {
            return MovementBodyCheck{status, refusal, coverage, version};
        };
        const auto& request = candidate.request();
        if (request.body.value != body.value || request.initial.hostState != 0
            || request.terminal.hostState != 0)
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        const auto center = path.bounds(0, path.duration());
        if (center.status != MovementStatus::ready)
            return answer(center.status);
        if (ground
            && (request.initial.support != floorSupport || request.terminal.support != floorSupport
                || center.bounds->minimum().y != .25 || center.bounds->maximum().y != .25))
            return answer(MovementStatus::refused, MovementRefusal::support);
        // O(P) work and O(1) scratch for P local boxes and one fixture obstacle,
        // excluding the model's bounds call. The fixture uses fixed orientations
        // and axis-aligned monotone trajectories. Each translated center bound
        // covers the entire sweep of its part without filling inter-part gaps.
        for (std::size_t index = 0; index < partCount; ++index) {
            if (!context.work.consume(1))
                return answer(MovementStatus::workLimit);
            const auto& part = parts[index];
            const auto swept = Aabb::fromCorners(center.bounds->minimum() + part.minimum(),
                                                 center.bounds->maximum() + part.maximum());
            if (!swept)
                return answer(MovementStatus::numericRange);
            if (obstacle && swept->overlaps(*obstacle))
                return answer(MovementStatus::refused, MovementRefusal::collision);
        }
        return answer(MovementStatus::ready);
    }
};

struct TwoRoutes final : MovementSource {
    struct Edge {
        SearchState from, to;
        double duration;
    };
    static constexpr std::array<Edge, 4> edges{
        {{{0}, {3}, 2}, {{0}, {1}, 2}, {{1}, {2}, 4}, {{2}, {3}, 2}}};
    std::array<MovementState, 4> states;
    std::shared_ptr<const MovementModel> model;

    TwoRoutes(std::array<MovementState, 4> states, std::shared_ptr<const MovementModel> model)
        : states(states), model(std::move(model)) {}

    TwoRoutes(bool ground, double maxSpeed) {
        const double y = ground ? .25 : 4;
        const auto support = ground ? std::optional{floorSupport} : std::nullopt;
        const Vec3 bypass = ground ? Vec3{0, 0, -2} : Vec3{0, 2, 0};
        const Vec3 start{0, y, 0}, end{4, y, 0};
        states = {{{start, {}, support, 0},
                   {start + bypass, {}, support, 0},
                   {end + bypass, {}, support, 0},
                   {end, {}, support, 0}}};
        model = MovementBuilder()
                    .kinematics({maxSpeed, 20, 8, 8},
                                ground ? MovementMetric::gravityPlane : MovementMetric::spatial)
                    .objective({1, 0, 0})
                    .contacts(ground ? MovementContact::continuousSupport
                                     : MovementContact::endpointSupport,
                              ground ? EndpointSupport::required : EndpointSupport::forbidden)
                    .velocityTransfer({})
                    .controlAcceleration(20)
                    .build({2, 1})
                    .model;
        require(bool(model), "fixture movement model");
    }

    SourceRevision revision() const noexcept override {
        return {3, 1};
    }
    MovementNodeResult state(SearchState id, WorkContext& context) override {
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= states.size())
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready, states[id.value]};
    }
    MovementLookup describe(SearchAction id, WorkContext& context) override {
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= edges.size())
            return {SearchSourceStatus::invalid, {}};
        const auto& edge = edges[id.value];
        return {SearchSourceStatus::ready,
                MovementTransition{
                    edge.from,
                    edge.to,
                    id,
                    model,
                    {states[edge.from.value], states[edge.to.value], body, edge.duration}}};
    }
    SearchSourceStatus
    expand(SearchState id, MovementTransitionSink& sink, WorkContext& context) override {
        for (std::size_t index = 0; index < edges.size(); ++index) {
            if (!context.work.consume(1))
                return SearchSourceStatus::workLimit;
            if (edges[index].from != id)
                continue;
            const auto proposal = describe({index}, context);
            if (proposal.status != SearchSourceStatus::ready)
                return proposal.status;
            if (!sink.offer(*proposal.transition))
                break;
        }
        return SearchSourceStatus::ready;
    }
};

void route(TwoRoutes& source, MovementWorld& world, bool detour, SourceRevision* edit = nullptr) {
    WorkBudget work(credits);
    auto& memory = *std::pmr::new_delete_resource();
    SearchRegistry registry;
    const NavigationSettings settings{std::string(searchAlgorithms::aStar),
                                      {32, 64, 1 << 18},
                                      checks,
                                      {8, 1 << 16, 1 << 16},
                                      {1e-6, 1e-6, 1e-6, .125, 1 << 16},
                                      1 << 16};
    auto resolved = NavigationConfigurationBuilder()
                        .common(settings, {4, 1})
                        .requestPolicy({})
                        .resolve({5, 1}, 256);
    require(bool(resolved.configuration), "fixture profile");
    auto built = NavigationBuilder()
                     .body(body, world)
                     .configuration(*resolved.configuration)
                     .search(registry)
                     .source(source, {0}, {3})
                     .build(source.states.front(), source.states.back(), {6, 1}, work, memory);
    require(bool(built.plan), "build navigation");
    auto& plan = *built.plan;
    require(plan.advance(16).phase == NavigationPhase::ready, "search and prepare route");
    const auto* sequence = plan.prepared();
    require(sequence && sequence->phases().size() == (detour ? 3U : 1U)
                && sequence->cost() == (detour ? 8 : 2),
            "selected route length and cost");
    for (std::size_t index = 0; index < sequence->phases().size(); ++index) {
        const auto& request = sequence->phases()[index].candidate.request();
        const std::size_t terminal = detour ? index + 1 : 3;
        require(request.body.value == body.value && request.terminal == source.states[terminal],
                "route keeps the expected body and waypoints");
    }
    auto execution = plan.execution({7, 1});
    require(bool(execution), "transfer prepared route to authority");
    if (edit)
        ++edit->revision;
    const auto proposal =
        execution->propose({body, world.revision(), 1, 0, source.states.front(), {}}, .125);
    if (edit) {
        require(!proposal.command
                    && proposal.update.report.problem.movement == MovementStatus::stale,
                "old geometry cannot authorize a command under a new revision");
    } else {
        require(proposal.command && proposal.command->kind() == MovementCommandKind::begin,
                "physical admission issues first command");
    }
}

void dimensions(bool ground) {
    TwoRoutes source(ground, 8);
    FixtureWorld world(ground);
    const double y = source.states.front().position.y;
    world.obstacle = Aabb::fromCorners({1.75, y - .125, 1.375}, {2.25, y + .125, 1.625});
    route(source, world, false);
    world.partCount = 2;
    ++world.version.revision;
    route(source, world, true);

    world.obstacle = Aabb::fromCorners({1.75, y - .125, .625}, {2.25, y + .125, .875});
    ++world.version.revision;
    route(source, world, false);
    world.parts[0] = world.parts[0].merged(world.parts[1]);
    world.partCount = 1;
    ++world.version.revision;
    route(source, world, true);
}

void height() {
    TwoRoutes source(false, 8);
    FixtureWorld world(false);
    world.obstacle = Aabb::fromCorners({1.75, 4.625, -.125}, {2.25, 4.875, .125});
    route(source, world, false);
    world.parts[0] = *Aabb::fromCorners({-.25, -.25, -.25}, {.25, 1, .25});
    ++world.version.revision;
    route(source, world, true);
}

void constraints() {
    FixtureWorld world(true);
    {
        TwoRoutes faster(true, 8);
        route(faster, world, false);
    }
    TwoRoutes slower(true, 4);
    route(slower, world, true);
}

void revisionsAndQuotas() {
    FixtureWorld world(false);
    TwoRoutes source(false, 8);
    world.partCount = 2;
    route(source, world, false, &world.version);
    const MovementRequest request{source.states.front(), source.states.back(), body, 2};
    auto& memory = *std::pmr::new_delete_resource();
    WorkBudget complete(credits);
    const auto result = prepareMovement(*source.model, request, world, checks, complete, memory);
    require(result.status == MovementStatus::ready && result.statistics.work > 1, "complete sweep");
    WorkBudget shortBudget(result.statistics.work - 1);
    const auto exhausted =
        prepareMovement(*source.model, request, world, checks, shortBudget, memory);
    require(exhausted.status == MovementStatus::workLimit && !exhausted.candidate,
            "work exhausted before checking second box");
    world.coverage = MovementCoverage::endpoints;
    ++world.version.revision;
    const auto partial = prepareMovement(*source.model, request, world, checks, complete, memory);
    require(partial.status == MovementStatus::unsupported
                && partial.refusal == MovementRefusal::coverage && !partial.candidate,
            "endpoint-only declaration cannot authorize movement");
}

// The fixture measures yaw in quarter turns. A token encodes a canonical
// orientation in [0, 4), with zero angular velocity at each graph node.
struct Turn {
    double start, delta;
};
std::optional<Turn> turn(const MovementRequest& request) {
    const auto start = std::bit_cast<double>(request.initial.hostState);
    const auto end = std::bit_cast<double>(request.terminal.hostState);
    if (!(start >= 0 && start < 4 && end >= 0 && end < 4))
        return {};
    return Turn{start >= 2 ? start - 4 : start, std::remainder(end - start, 4)};
}

struct TurnModel final : MovementModel {
    SourceRevision version;
    double maximumSpeed, maximumAcceleration;

    TurnModel(SourceRevision version, double maximumSpeed, double maximumAcceleration)
        : version(version), maximumSpeed(maximumSpeed), maximumAcceleration(maximumAcceleration) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementPrediction predict(const MovementRequest& request, Vec3, WorkContext&) const override {
        const auto motion = turn(request);
        if (!motion || request.initial.position != request.terminal.position
            || request.initial.velocity != Vec3{} || request.terminal.velocity != Vec3{}
            || request.initial.support != request.terminal.support)
            return {MovementStatus::unsupported, MovementRefusal::capability, {}};
        // Exact extrema of the derivatives of the monotone cubic 3u² - 2u³.
        const auto rate = std::abs(motion->delta) / request.duration;
        if (1.5 * rate > maximumSpeed)
            return {MovementStatus::refused, MovementRefusal::velocity, {}};
        if (6 * rate / request.duration > maximumAcceleration)
            return {MovementStatus::refused, MovementRefusal::acceleration, {}};
        return {MovementStatus::ready,
                MovementRefusal::none,
                {{},
                 {},
                 request.duration,
                 0,
                 request.initial.support ? MovementContact::continuousSupport
                                         : MovementContact::endpointSupport}};
    }
    MovementSampleResult
    sample(const MovementCandidate& candidate, double t, WorkContext&) const override {
        const auto& request = candidate.request();
        auto pose = request.initial.hostState;
        if (t == request.duration)
            pose = request.terminal.hostState;
        else if (t > 0) {
            const auto motion = *turn(request);
            const auto u = t / request.duration;
            auto angle = motion.start + motion.delta * u * u * (3 - 2 * u);
            if (angle < 0)
                angle += 4;
            if (angle >= 4)
                angle -= 4;
            pose = std::bit_cast<std::uint64_t>(angle);
        }
        return {MovementStatus::ready, {request.initial.position, {}, {}, pose}};
    }
    MovementBoundsResult
    bounds(const MovementCandidate& candidate, double, double, WorkContext&) const override {
        const auto point = candidate.request().initial.position;
        return {MovementStatus::ready, Aabb::fromCorners(point, point)};
    }
};

struct TurnWorld final : MovementWorld {
    static constexpr double wall = 1;
    SourceRevision version{9, 1};
    SourceRevision modelRevision;
    MovementState origin;
    std::size_t partCount{1};

    TurnWorld(SourceRevision modelRevision, MovementState origin)
        : modelRevision(modelRevision), origin(origin) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    Vec3 gravity() const noexcept override {
        return {0, -10, 0};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory&,
                               WorkContext& context) override {
        const auto answer = [&](MovementStatus status,
                                MovementRefusal refusal = MovementRefusal::none) {
            return MovementBodyCheck{status, refusal, MovementCoverage::wholeMovement, version};
        };
        const auto& request = candidate.request();
        if (request.body.value != body.value || candidate.modelRevision() != modelRevision
            || request.initial.position != origin.position
            || request.initial.support != origin.support)
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        const auto motion = *turn(request);
        const auto end = motion.start + motion.delta;
        const auto lo = std::min(motion.start, end), hi = std::max(motion.start, end);
        const bool backHalf = lo >= -2 && hi <= 0;
        const bool frontCardinal = lo <= 1 && hi >= 1;
        // For each local point, x = local.x*cos(yaw) + local.z*sin(yaw).
        // The back half has sin <= 0, while yaw = 1 maps x exactly to local.z.
        // One credit per part, O(P) worst-case work and O(1) scratch.
        bool uncertain = false;
        for (std::size_t index = 0; index < partCount; ++index) {
            if (!context.work.consume(1))
                return answer(MovementStatus::workLimit);
            const auto& part = localParts[index];
            const auto maxX = std::max(-part.minimum().x, part.maximum().x);
            const auto zContribution = backHalf ? std::max(0., -part.minimum().z)
                                                : std::max(-part.minimum().z, part.maximum().z);
            if (maxX + zContribution < wall)
                continue;
            if (frontCardinal && part.maximum().z >= wall)
                return answer(MovementStatus::refused, MovementRefusal::collision);
            uncertain = true;
        }
        return uncertain ? answer(MovementStatus::unsupported, MovementRefusal::coverage)
                         : answer(MovementStatus::ready);
    }
};

void rotation(bool ground) {
    const auto at = [ground](double yaw) {
        return MovementState{{0, ground ? .25 : 4, 0},
                             {},
                             ground ? std::optional{floorSupport} : std::nullopt,
                             std::bit_cast<std::uint64_t>(yaw)};
    };
    const auto model = std::make_shared<TurnModel>(SourceRevision{8, 1}, 2, 4);
    TwoRoutes source({at(0), at(3.5), at(2.5), at(2)}, model);
    TurnWorld world(model->revision(), source.states.front());
    route(source, world, false);
    world.partCount = 2;
    ++world.version.revision;
    route(source, world, true);

    WorkBudget work(credits);
    auto& memory = *std::pmr::new_delete_resource();
    const auto prepare =
        [&](const MovementModel& movement, const MovementState& a, const MovementState& b) {
            return prepareMovement(movement, {a, b, body, 2}, world, checks, work, memory);
        };
    const auto& start = source.states.front();
    const auto& end = source.states.back();
    require(prepare(*model, start, start).status == MovementStatus::ready
                && prepare(*model, end, end).status == MovementStatus::ready,
            "both endpoint poses of the colliding turn are free");
    const auto contact = prepare(*model, start, end);
    require(contact.status == MovementStatus::refused
                && contact.refusal == MovementRefusal::collision,
            "offset part hits the wall between free poses");
    const auto unknown = prepare(*model, start, at(.5));
    require(unknown.status == MovementStatus::unsupported && !unknown.candidate,
            "overlapping bound without a contact witness cannot certify motion");
    const TurnModel limitedSpeed({8, 2}, 1, 4), limitedAcceleration({8, 3}, 2, 2);
    require(prepare(limitedSpeed, start, end).refusal == MovementRefusal::velocity
                && prepare(limitedAcceleration, start, end).refusal
                       == MovementRefusal::acceleration,
            "angular limits apply before body validation");
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "ground")
            dimensions(true);
        else if (category == "volume") {
            dimensions(false);
            height();
        } else if (category == "constraints")
            constraints();
        else if (category == "revisions-quotas")
            revisionsAndQuotas();
        else if (category == "rotation") {
            rotation(true);
            rotation(false);
        } else
            return 2;
        std::printf("PASS compound body %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "compound body: %s\n", error.what());
        return 1;
    }
}
