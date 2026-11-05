// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/joined_movement.h>
#include <rgn/planning/volume_movement.h>
#include "support/tracking_resource.h"
#include "support/volume_scene.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
using namespace rgn;
using rgn_tests::box;
constexpr MovementBody body{41};
constexpr MovementSupport left{1}, right{2};
constexpr SourceRevision groundModel{51, 1}, airModel{51, 2}, linkModel{51, 3};
constexpr SourceRevision joinedRevision{52, 1};
constexpr double half = .25, step = .125;
constexpr std::uint64_t credits = 1000000;

void require(bool valid, const char* message) {
    if (!valid)
        throw std::runtime_error(message);
}

struct Host final : GroundStateSampler, MovementWorld {
    Vec3 origin;
    SourceRevision version{53, 1};
    bool blocked;
    std::size_t blockedLinks{};

    Host(Vec3 origin, bool blocked) : origin(origin), blocked(blocked) {}

    SourceRevision revision() const noexcept override {
        return version;
    }

    Vec3 gravity() const noexcept override {
        return {0, -8, 0};
    }

    std::optional<MovementSupport> support(Vec3 world) const noexcept {
        const auto p = world - origin;
        if (p.y != half || p.z < half || p.z > 8 - half)
            return {};
        if (p.x >= half && p.x <= 6 - half)
            return left;
        if (p.x >= 10 + half && p.x <= 16 - half)
            return right;
        return {};
    }

    SearchSourceStatus sample(const GroundMesh&,
                              std::uint32_t,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        if (!context.work.consume(1))
            return SearchSourceStatus::workLimit;
        local.y = half;
        const auto p = local + origin;
        const auto floor = support(p);
        if (floor && !sink.offer({p, {}, floor, 0}))
            return SearchSourceStatus::invalid;
        return SearchSourceStatus::ready;
    }

    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        const auto answer = [&](MovementStatus status,
                                MovementRefusal refusal = MovementRefusal::none) {
            return MovementBodyCheck{status, refusal, MovementCoverage::wholeMovement, version};
        };
        if (!context.work.consume(1))
            return answer(MovementStatus::workLimit);
        const auto& request = candidate.request();
        if (request.body.value != body.value || request.initial.hostState != 0
            || request.terminal.hostState != 0)
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        const auto from = request.initial.position - origin;
        const auto to = request.terminal.position - origin;
        if (support(request.initial.position) != request.initial.support
            || support(request.terminal.position) != request.terminal.support)
            return answer(MovementStatus::refused, MovementRefusal::support);

        if (candidate.modelRevision() == groundModel) {
            // Equal support and zero endpoint velocities keep this cubic inside
            // the convex support region for the full interval.
            if (request.initial.support != request.terminal.support
                || request.initial.velocity != Vec3{} || request.terminal.velocity != Vec3{})
                return answer(MovementStatus::refused, MovementRefusal::support);
        } else if (candidate.modelRevision() == linkModel) {
            if (bool(request.initial.support) == bool(request.terminal.support) || from.x != to.x
                || from.z != to.z)
                return answer(MovementStatus::refused, MovementRefusal::capability);
        } else if (candidate.modelRevision() != airModel) {
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        }

        const auto swept = trajectory.bounds(0, trajectory.duration());
        if (swept.status != MovementStatus::ready)
            return answer(swept.status);
        if (!swept.bounds)
            return answer(MovementStatus::invalidInput);
        const auto low = swept.bounds->minimum() - origin - Vec3{half, half, half};
        const auto high = swept.bounds->maximum() - origin + Vec3{half, half, half};
        // The enclosure covers the entire axis-aligned body. The floor allows
        // contact but never penetration. Arithmetic tolerance matches the
        // fixture's bounded coordinates and independent observation tolerances.
        if (low.y < -1e-7 || box(low, high).overlaps(box({6, 0, 0}, {10, 2, 8})))
            return answer(MovementStatus::refused, MovementRefusal::collision);
        if (blocked && box(low, high).overlaps(box({3.5, 1.5, 3.5}, {4.5, 2, 4.5}))) {
            if (candidate.modelRevision() == linkModel)
                ++blockedLinks;
            return answer(MovementStatus::refused, MovementRefusal::collision);
        }
        return answer(MovementStatus::ready);
    }
};

std::shared_ptr<const MovementModel> model(SourceRevision revision, EndpointSupport support) {
    auto result =
        MovementBuilder()
            .kinematics({24, 64, 16, 2}, MovementMetric::spatial)
            .objective({1, 0, 0})
            .contacts(support == EndpointSupport::required ? MovementContact::continuousSupport
                                                           : MovementContact::endpointSupport,
                      support)
            .velocityTransfer(std::nullopt)
            .controlAcceleration(72)
            .build(revision);
    require(bool(result.model), "declared movement model");
    return std::move(result.model);
}

struct Fixture {
    rgn_tests::TrackingResource memory;
    Host host;
    rgn_tests::BoxVolumeGeometry geometry;
    std::unique_ptr<GroundMesh> mesh;
    std::unique_ptr<Volume> volume;
    std::unique_ptr<GroundMovementSource> ground;
    std::unique_ptr<MovementSource> air;
    std::array<MovementState, 4> floor;
    MovementState airStart, airEnd;
    std::array<MovementSourceLink, 2> links;
    SearchState volumeStart, volumeEnd;

    explicit Fixture(Vec3 origin = {},
                     bool blocked = false,
                     bool missing = false,
                     bool coincident = false)
        : host(origin, blocked), floor{{{origin + Vec3{2, half, 4}, {}, left, 0},
                                        {origin + Vec3{4, half, 4}, {}, left, 0},
                                        {origin + Vec3{12, half, 4}, {}, right, 0},
                                        {origin + Vec3{14, half, 4}, {}, right, 0}}},
          airStart{{4, coincident ? half : 4, 4}, coincident ? Vec3{} : Vec3{0, 1, 0}, {}, 0},
          airEnd{{12, 4, 4}, {0, -1, 0}, {}, 0} {
        WorkBudget setup(credits);
        const GroundFrame frame{origin, GroundUpAxis::positiveY};
        std::array<Triangle, 4> triangles;
        for (std::size_t index = 0; index < 2; ++index) {
            const double x = 10. * static_cast<double>(index);
            const auto a = origin + Vec3{x, 0, 0}, b = origin + Vec3{x, 0, 8};
            const auto c = origin + Vec3{x + 6, 0, 8}, d = origin + Vec3{x + 6, 0, 0};
            triangles[index * 2] = {a, b, c};
            triangles[index * 2 + 1] = {a, c, d};
        }
        auto builtMesh =
            RecastGroundBuilder().build({triangles, frame, box({-1, -1, -1}, {17, 2, 9}), {54, 1}},
                                        {.5, .25, 1, .25, .25, 45, 1.3F, 12, 0, 0, 6, .0001},
                                        {1 << 20, 1 << 20, 4096},
                                        setup,
                                        memory);
        require(bool(builtMesh.mesh), "native Ground mesh");
        mesh = std::move(builtMesh.mesh);
        const std::array<double, 1> groundTime{1}, airTime{2};
        const std::array groundChoices{
            MovementChoice{model(groundModel, EndpointSupport::required), 3, groundTime}};
        auto builtGround = buildGroundMovementSource(*mesh,
                                                     host,
                                                     groundChoices,
                                                     body,
                                                     {2, .5},
                                                     {128, 1 << 18},
                                                     {54, 2},
                                                     setup,
                                                     memory,
                                                     floor);
        require(bool(builtGround.source), "native Ground proposals");
        ground = std::move(builtGround.source);

        if (missing)
            geometry.missing.push_back(box({14, 6, 6}, {16, 8, 8}));
        auto builtVolume =
            SparseVolumeBuilder().build(geometry,
                                        {box({0, 0, 0}, {16, 8, 8}), origin, {55, 1}},
                                        VolumeSettings(3),
                                        {1 << 20, 1 << 20, 1 << 20},
                                        setup,
                                        memory);
        require(bool(builtVolume.volume), "native Volume geometry");
        volume = std::move(builtVolume.volume);
        const std::array variants{VolumeMovementVariant{{}, 0}};
        const std::array airChoices{
            MovementChoice{model(airModel, EndpointSupport::forbidden), 12, airTime}};
        auto builtAir = buildVolumeMovementSource(*volume,
                                                  airStart,
                                                  airEnd,
                                                  variants,
                                                  airChoices,
                                                  body,
                                                  {1 << 18, 1 << 18, 128},
                                                  {55, 2},
                                                  setup,
                                                  memory);
        require(bool(builtAir.source), "native Volume proposals");
        air = std::move(builtAir.source);
        volumeStart =
            *JoinedMovementSource::stateId(MovementSourceSlot::second, builtAir.initialState);
        volumeEnd = *JoinedMovementSource::stateId(MovementSourceSlot::second, builtAir.goalState);
        const auto transfer = model(linkModel, EndpointSupport::any);
        links = {MovementSourceLink{{1}, volumeStart, transfer, 2},
                 MovementSourceLink{volumeEnd, {2}, transfer, 2}};
    }

    JoinedMovementBuild join(std::span<const MovementSourceLink> selected, WorkBudget& work) {
        WorkContext context{work, memory};
        return JoinedMovementSource::build(
            {*ground, {}}, {*air, volume->origin()}, selected, body, joinedRevision, context);
    }

    NavigationBuild plan(MovementSource& source,
                         WorkBudget& work,
                         std::string_view algorithm,
                         SearchState start = {0},
                         SearchState goal = {3}) {
        const NavigationSettings settings{std::string(algorithm),
                                          {512, 4096, 1 << 20},
                                          {4096, 1e-7, 1e-7},
                                          {16, 1 << 18, 1 << 18},
                                          {1e-7, 1e-7, 1e-7, step, 4096},
                                          1 << 16};
        const auto config = NavigationConfigurationBuilder()
                                .common(settings, {56, 1})
                                .requestPolicy({})
                                .resolve({56, 2}, 256);
        require(bool(config.configuration), "resolved navigation settings");
        WorkContext context{work, memory};
        const auto initial = source.state(start, context);
        const auto terminal = source.state(goal, context);
        require(initial.state && terminal.state, "canonical query endpoints");
        SearchRegistry registry;
        return NavigationBuilder()
            .body(body, host)
            .configuration(*config.configuration)
            .search(registry)
            .source(source, start, goal)
            .build(*initial.state, *terminal.state, {56, 3}, work, memory);
    }
};

void journey(Fixture& fixture, std::string_view algorithm) {
    WorkBudget work(credits);
    auto joined = fixture.join(fixture.links, work);
    require(bool(joined.source), "joined source");
    auto plan = fixture.plan(*joined.source, work, algorithm);
    require(bool(plan.plan), "mixed route planning");
    const auto report = plan.plan->advance(512);
    require(report.search.status == SearchStatus::found && plan.plan->prepared(),
            "one physically prepared mixed route");
    auto execution = plan.plan->execution({57, 1});
    require(bool(execution), "one authority for all phases");
    MovementObservation observed{body, fixture.host.revision(), 1, 0, fixture.floor.front(), {}};
    constexpr std::array models{groundModel, linkModel, airModel, linkModel, groundModel};
    std::size_t phase = 0;
    for (unsigned tick = 0; tick < 96 && execution->report().phase != ExecutionPhase::completed;
         ++tick) {
        const auto next = execution->propose(observed, step);
        require(bool(next.command), "mixed route command");
        const auto& command = *next.command;
        const auto& candidate = command.candidate();
        const auto& request = candidate.request();
        require(candidate.request().body.value == body.value
                    && candidate.sourceRevision() == observed.source
                    && command.before().version == observed.version,
                "body and current observation are bound to every command");
        if (command.kind() == MovementCommandKind::begin
            || command.kind() == MovementCommandKind::transition) {
            require(phase < models.size() && candidate.modelRevision() == models[phase],
                    "native Ground, explicit link, native Volume, explicit link, native Ground");
            require(observed.state == request.initial
                        && (phase == 0 ? !observed.owner : observed.owner == command.execution()),
                    "canonical state and owner are preserved at the junction");
            if (phase == 2 || phase == 3) {
                const auto local = phase == 2 ? fixture.airStart : fixture.airEnd;
                require(observed.state.position == local.position + fixture.volume->origin()
                            && observed.state.velocity == local.velocity && !observed.state.support,
                        "translated air anchor preserves nonzero physical velocity");
            }
            require(candidate.program().initialVelocityChange == Vec3{}
                        && candidate.program().terminalVelocityChange == Vec3{},
                    "host control has no hidden impulses");
            observed.owner = command.execution();
            ++phase;
        } else {
            require(command.kind() == MovementCommandKind::advance
                        && observed.owner == command.execution(),
                    "same owner while moving");
            // Independent integration of the declared cubic force: use its
            // Hermite basis and first derivative from the actual endpoints.
            const auto u = command.end() / request.duration;
            const auto u2 = u * u, u3 = u2 * u;
            const auto delta = request.terminal.position - request.initial.position;
            const auto v0 = request.initial.velocity, v1 = request.terminal.velocity;
            const auto p = request.initial.position + delta * (3 * u2 - 2 * u3)
                           + v0 * (request.duration * (u3 - 2 * u2 + u))
                           + v1 * (request.duration * (u3 - u2));
            const auto v = delta * ((6 * u - 6 * u2) / request.duration) + v0 * (3 * u2 - 4 * u + 1)
                           + v1 * (3 * u2 - 2 * u);
            observed.state = {p, v, fixture.host.support(p), 0};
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
    require(execution->report().phase == ExecutionPhase::completed && phase == models.size()
                && observed.state == fixture.floor.back() && observed.time == 8 && !observed.owner,
            "one complete journey with observed arrival and authority release");
}

void refusals() {
    Fixture blocked({}, true);
    WorkBudget work(credits);
    auto source = blocked.join(blocked.links, work);
    require(bool(source.source), "blocked source keeps declared topology");
    auto plan = blocked.plan(*source.source, work, searchAlgorithms::aStar);
    require(plan.plan && plan.plan->advance(512).search.status == SearchStatus::noPath
                && !plan.plan->prepared() && blocked.host.blockedLinks > 0,
            "body collision rejects the explicit launch during search");

    Fixture coincident({}, false, false, true);
    auto separate = coincident.join({}, work);
    require(bool(separate.source), "two sources without links");
    WorkContext context{work, coincident.memory};
    const auto floor = separate.source->state({1}, context);
    const auto air = separate.source->state(coincident.volumeStart, context);
    require(floor.state && air.state && floor.state->position == air.state->position
                && floor.state->velocity == air.state->velocity && floor.state->support
                && !air.state->support,
            "coincident coordinates preserve distinct states");
    auto noLink = coincident.plan(
        *separate.source, work, searchAlgorithms::dijkstra, {1}, coincident.volumeStart);
    require(noLink.plan && noLink.plan->advance(512).search.status == SearchStatus::noPath,
            "coincident states never create an implicit link");

    Fixture incomplete({}, false, true);
    auto partial = incomplete.join({}, work);
    require(bool(partial.source), "incomplete geometry retains its source");
    auto missing = incomplete.plan(*partial.source, work, searchAlgorithms::aStar);
    require(missing.plan && missing.plan->advance(512).search.status == SearchStatus::missingData
                && !missing.plan->prepared(),
            "unknown Volume must not become noPath");
}

void revisions() {
    Fixture fixture;
    WorkBudget work(credits);
    auto joined = fixture.join(fixture.links, work);
    require(bool(joined.source), "source for revision check");
    auto plan = fixture.plan(*joined.source, work, searchAlgorithms::aStar);
    require(plan.plan && plan.plan->advance(1).search.status == SearchStatus::inProgress,
            "one expansion before invalidation");
    ++fixture.host.version.revision;
    WorkContext context{work, fixture.memory};
    require(joined.source->revision() != joinedRevision
                && joined.source->state(fixture.volumeStart, context).status
                       == SearchSourceStatus::stale
                && plan.plan->advance(512).problem.issue == NavigationIssue::stale
                && !plan.plan->prepared(),
            "a changed child invalidates the whole search");
}

void resources() {
    Fixture fixture;
    WorkBudget shortSetup(2);
    const auto failed = fixture.join(fixture.links, shortSetup);
    require(failed.status == SearchSourceStatus::workLimit && !failed.source
                && shortSetup.used() == 2,
            "partial link table never publishes");
    WorkBudget setup(credits);
    const std::array reversed{fixture.links[1], fixture.links[0]};
    require(fixture.join(reversed, setup).status == SearchSourceStatus::invalid,
            "unsorted link index is rejected");
    require(!JoinedMovementSource::stateId(MovementSourceSlot::second, {std::uint64_t{1} << 62}),
            "unrepresentable child ID is never aliased");
    const auto allocations = fixture.memory.allocations;
    auto joined = fixture.join(fixture.links, setup);
    require(joined.source && fixture.memory.allocations == allocations,
            "join borrows the index and children without allocating");
    WorkBudget work(16);
    auto plan = fixture.plan(*joined.source, work, searchAlgorithms::aStar);
    require(plan.plan && plan.plan->advance(512).search.status == SearchStatus::workLimit
                && !plan.plan->prepared() && work.exhausted(),
            "both sources and validation share a single exhausted grant");
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    try {
        const std::string_view category = argv[1];
        if (category == "journey") {
            Fixture fixture;
            journey(fixture, searchAlgorithms::aStar);
        } else if (category == "frame") {
            Fixture fixture({1024, -2048, 4096});
            journey(fixture, searchAlgorithms::dijkstra);
        } else if (category == "refusals") {
            refusals();
        } else if (category == "revisions") {
            revisions();
        } else if (category == "resources") {
            resources();
        } else {
            return 2;
        }
        std::printf("PASS joined movement %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Joined movement: %s\n", error.what());
        return 1;
    }
}
