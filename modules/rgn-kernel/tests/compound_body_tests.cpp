// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include <array>
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
constexpr MovementBody body{1};
constexpr std::uint64_t credits = 10000;
constexpr MovementSupport floorSupport{1};
const MovementChecks checks{4096, 1e-7, 1e-7};

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

struct FixtureWorld final : MovementWorld {
    SourceRevision version{1, 1};
    std::array<Aabb, 2> parts{*Aabb::fromCorners({-.25, -.25, -.25}, {.25, .25, .25}),
                              *Aabb::fromCorners({-.25, -.25, 1.25}, {.25, .25, 1.75})};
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

void route(TwoRoutes& source, FixtureWorld& world, bool detour, bool stale = false) {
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
    if (stale)
        ++world.version.revision;
    const auto proposal =
        execution->propose({body, world.revision(), 1, 0, source.states.front(), {}}, .125);
    if (stale) {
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
    route(source, world, false, true);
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
        else
            return 2;
        std::printf("PASS compound body %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "compound body: %s\n", error.what());
        return 1;
    }
}
