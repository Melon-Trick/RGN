// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/joined_movement.h>
#include <rgn/planning/regional_movement.h>
#include <rgn/planning/volume_movement.h>
#include "support/tracking_resource.h"
#include "support/volume_scene.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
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

std::shared_ptr<const MovementModel>
model(SourceRevision revision, EndpointSupport support, double maximumDuration = 2) {
    auto result =
        MovementBuilder()
            .kinematics({24, 64, 16, maximumDuration}, MovementMetric::spatial)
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

struct SceneVariant {
    bool blocked{}, missing{}, coincident{}, rotated{}, nonCardinal{}, inclinedVelocity{};
    bool alternateLaunch{};
};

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
    std::optional<MovementSourceLink> alternateLaunch;
    SearchState volumeStart, volumeEnd;
    SearchState volumeLocalStart, volumeLocalEnd;
    RigidRotation volumeRotation;
    std::optional<double> positionError{0}, velocityError;

    explicit Fixture(Vec3 origin = {}, SceneVariant variant = {})
        : host(origin, variant.blocked), floor{{{origin + Vec3{2, half, 4}, {}, left, 0},
                                                {origin + Vec3{4, half, 4}, {}, left, 0},
                                                {origin + Vec3{12, half, 4}, {}, right, 0},
                                                {origin + Vec3{14, half, 4}, {}, right, 0}}},
          airStart{origin + Vec3{4, variant.coincident ? half : 4, 4},
                   variant.coincident ? Vec3{} : Vec3{0, 1, 0},
                   {},
                   0},
          airEnd{origin + Vec3{12, 4, 4}, {0, -1, 0}, {}, 0} {
        if (variant.nonCardinal || variant.inclinedVelocity) {
            airStart.velocity = {0.6, 1, -0.8};
            airEnd.velocity = {0.6, -1, -0.8};
        }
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

        if (variant.missing)
            geometry.missing.push_back(box({14, 6, 6}, {16, 8, 8}));
        auto volumeOrigin = origin;
        // The alternate scene's free root center is directly above the
        // leftmost Ground anchor, clear of the shutter at x=4.
        auto localBounds = box({variant.alternateLaunch ? -12. : 0., 0, 0}, {16, 8, 8});
        auto localStart = airStart, localEnd = airEnd;
        localStart.position = localStart.position - origin;
        localEnd.position = localEnd.position - origin;
        if (variant.rotated) {
            using enum CardinalAxis;
            constexpr auto rotation = CardinalRotation::fromAxes(positiveY, negativeZ, negativeX);
            static_assert(rotation.has_value());
            volumeRotation = *rotation;
            volumeOrigin = origin + Vec3{20, -2, 12};
            localBounds = box({2, 4, 4}, {10, 12, 20});
            // Independent inverse of (x, y, z) -> (-z, x, -y). The bounds
            // above enclose the same world region after the shifted rotation.
            const auto inverse = [](Vec3 value) { return Vec3{value.y, -value.z, -value.x}; };
            localStart.position = inverse(airStart.position - volumeOrigin);
            localStart.velocity = inverse(airStart.velocity);
            localEnd.position = inverse(airEnd.position - volumeOrigin);
            localEnd.velocity = inverse(airEnd.velocity);
        } else if (variant.nonCardinal) {
            const auto rotation = RigidRotation::fromQuaternion(2, {0, 1, 0});
            require(rotation.has_value(), "the noncardinal frame is a proper rotation");
            volumeRotation = *rotation;
            volumeOrigin = origin + Vec3{4, 0, 4};
            localBounds = box({-8, 0, -8}, {16, 8, 16});
            // Independent inverse. Quaternion (2,0,1,0) gives cos=3/5
            // and sin=4/5 around Y, so the local air chord has delta (24/5,0,32/5).
            localStart.position = {0, 4, 0};
            localEnd.position = {24. / 5, 4, 32. / 5};
            localStart.velocity = {1, 1, 0};
            localEnd.velocity = {1, -1, 0};
            positionError = 1e-10;
            velocityError = 1e-12;
        }
        auto builtVolume = SparseVolumeBuilder().build(geometry,
                                                       {localBounds, volumeOrigin, {55, 1}},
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
                                                  localStart,
                                                  localEnd,
                                                  variants,
                                                  airChoices,
                                                  body,
                                                  {1 << 18, 1 << 18, 128},
                                                  {55, 2},
                                                  setup,
                                                  memory);
        require(bool(builtAir.source), "native Volume proposals");
        air = std::move(builtAir.source);
        volumeLocalStart = builtAir.initialState;
        volumeLocalEnd = builtAir.goalState;
        volumeStart =
            *JoinedMovementSource::stateId(MovementSourceSlot::second, builtAir.initialState);
        volumeEnd = *JoinedMovementSource::stateId(MovementSourceSlot::second, builtAir.goalState);
        const auto transfer = model(linkModel, EndpointSupport::any, 4);
        links = {MovementSourceLink{{1}, volumeStart, transfer, 2},
                 MovementSourceLink{volumeEnd, {2}, transfer, 2}};
        if (variant.alternateLaunch) {
            WorkContext context{setup, memory};
            const auto cell = volume->locate({2, 4, 4}, context);
            require(cell.cell && cell.cell->leaf && cell.cell->region == VolumeRegion::free,
                    "alternate launch has an explicit free Volume leaf");
            // One configured velocity variant: geometric leaf ID + two anchors.
            const auto local = SearchState{std::uint64_t{cell.cell->id.value} + 2};
            const auto target = JoinedMovementSource::stateId(MovementSourceSlot::second, local);
            require(bool(target), "encodable alternate launch");
            alternateLaunch = MovementSourceLink{{0}, *target, transfer, 4};
        }
    }

    JoinedMovementBuild join(std::span<const MovementSourceLink> selected, WorkBudget& work) {
        WorkContext context{work, memory};
        return JoinedMovementSource::build(
            {*ground, {}},
            {*air, volume->origin(), volumeRotation, positionError, velocityError},
            selected,
            body,
            joinedRevision,
            context);
    }

    static NavigationConfiguration configuration(std::string_view algorithm) {
        const NavigationSettings settings{std::string(algorithm),
                                          {512, 4096, 1 << 20},
                                          {4096, 1e-7, 1e-7},
                                          {16, 1 << 18, 1 << 18},
                                          {1e-7, 1e-7, 1e-7, step, 4096},
                                          1 << 16,
                                          NavigationIncrementalResources{1 << 18, 32}};
        auto config = NavigationConfigurationBuilder()
                          .common(settings, {56, 1})
                          .requestPolicy({})
                          .resolve({56, 2}, 256);
        require(bool(config.configuration), "resolved navigation settings");
        return std::move(*config.configuration);
    }

    NavigationBuild plan(MovementSource& source,
                         WorkBudget& work,
                         std::string_view algorithm,
                         SearchState start = {0},
                         SearchState goal = {3}) {
        const auto config = configuration(algorithm);
        WorkContext context{work, memory};
        const auto initial = source.state(start, context);
        const auto terminal = source.state(goal, context);
        require(initial.state && terminal.state, "canonical query endpoints");
        SearchRegistry registry;
        return NavigationBuilder()
            .body(body, host)
            .configuration(config)
            .search(registry)
            .source(source, start, goal)
            .build(*initial.state, *terminal.state, {56, 3}, work, memory);
    }

    NavigationBuild plan(RegionalMovementWindow window, WorkBudget& work) {
        const auto config = configuration(searchAlgorithms::aStar);
        SearchRegistry registry;
        return NavigationBuilder()
            .body(body, host)
            .configuration(config)
            .search(registry)
            .buildRegional(std::move(window), work, memory);
    }
};

class RegionalProvider final : public RegionalMovementProvider {
public:
    explicit RegionalProvider(std::shared_ptr<Fixture> fixture) : fixture_(std::move(fixture)) {}

    RegionalMovementLoad
    load(SourceRevision revision, WorkBudget& work, std::pmr::memory_resource& memory) override {
        if (!work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        const auto origin = fixture_->host.origin;
        const auto bounds = box(origin - Vec3{1, 1, 1}, origin + Vec3{17, 9, 9});
        const bool ground = revision == fixture_->ground->revision();
        if (!ground && revision != fixture_->air->revision())
            return {SearchSourceStatus::missingData, {}};
        // The lease is charged to its window. The native geometry is shared
        // immutable fixture data and is deliberately outside the lease bytes.
        auto lease = std::allocate_shared<std::shared_ptr<Fixture>>(
            std::pmr::polymorphic_allocator<std::shared_ptr<Fixture>>(&memory), fixture_);
        if (ground)
            return {SearchSourceStatus::ready,
                    LoadedMovementRegion{{std::move(lease), fixture_->ground.get()}, bounds}};
        return {SearchSourceStatus::ready,
                LoadedMovementRegion{{std::move(lease), fixture_->air.get()},
                                     bounds,
                                     fixture_->volume->origin(),
                                     fixture_->volumeRotation,
                                     fixture_->positionError,
                                     fixture_->velocityError}};
    }

private:
    std::shared_ptr<Fixture> fixture_;
};

struct MixedRelay {
    SourceRevision incoming, permit;
    std::size_t boundaryPhase;
    bool revoke;
};

MovementObservation observeJourney(Fixture&,
                                   MovementExecution&,
                                   const MovementState&,
                                   std::span<const SourceRevision>,
                                   std::optional<SourceRevision> = {},
                                   std::optional<MixedRelay> = {});

void regional(bool nonCardinal = false) {
    auto fixture = std::make_shared<Fixture>(
        Vec3{1024, -2048, 4096}, SceneVariant{.rotated = !nonCardinal, .nonCardinal = nonCardinal});
    RegionalProvider provider(fixture);
    WorkBudget work(credits);
    const RegionalMovementRequest request{
        {fixture->ground->revision(), {0}},
        {fixture->air->revision(), fixture->volumeLocalEnd},
        RegionalMovementPort{{1}, fixture->volumeLocalStart, fixture->links[0].model, 2},
        body,
        joinedRevision};
    auto built = RegionalMovementWindow::build(provider, request, 1 << 16, work, fixture->memory);
    require(built.status == SearchSourceStatus::ready && built.window,
            "loaded regional window over native Ground and Volume");
    if (nonCardinal)
        std::printf("noncardinal regional load=%zu peak=%zu control=%zu work=%llu\n",
                    built.statistics.residentBytes,
                    built.statistics.peakBytes,
                    built.statistics.controlBytes,
                    static_cast<unsigned long long>(built.statistics.work));
    const auto& endpoints = built.window->endpoints();
    require(endpoints.request.initial == fixture->floor.front()
                && endpoints.request.terminal == fixture->airEnd,
            "native frames preserve canonical body state");
    auto plan = fixture->plan(std::move(*built.window), work);
    require(plan.plan && plan.plan->advance(512).search.status == SearchStatus::found
                && plan.plan->prepared(),
            "physical regional path found");
    const auto phases = plan.plan->prepared()->phases();
    require(phases.size() == 3 && phases[1].candidate.modelRevision() == linkModel
                && phases[1].candidate.request().terminal == fixture->airStart
                && phases[2].candidate.request().initial == fixture->airStart,
            "native regions connect at the declared nonzero world velocity");
    auto execution = plan.plan->execution({57, 1});
    require(bool(execution), "native passage transfers its regional lease");
    constexpr std::array models{groundModel, linkModel, airModel};
    const auto observed =
        observeJourney(*fixture, *execution, fixture->floor.front(), models, joinedRevision);
    require(observed.state == fixture->airEnd && observed.time == 5 && execution->arrival()
                && execution->arrival()->state == fixture->airEnd,
            "native crossing reports the actual airborne terminal state");
}

void regionalRelay(bool revoke) {
    auto fixture =
        std::make_shared<Fixture>(Vec3{1024, -2048, 4096}, SceneVariant{.rotated = true});
    RegionalProvider provider(fixture);
    WorkBudget work(credits);
    const auto baseline = fixture->memory.live;
    constexpr std::size_t capacity = 1 << 16;
    constexpr SourceRevision landingRevision{52, 2}, permit{58, 1};
    const RegionalMovementAnchor frontier{fixture->air->revision(), fixture->volumeLocalEnd};
    const RegionalMovementRequest takeoff{
        {fixture->ground->revision(), {0}},
        frontier,
        RegionalMovementPort{{1}, fixture->volumeLocalStart, fixture->links[0].model, 2},
        body,
        joinedRevision};
    const RegionalMovementRequest landing{
        frontier,
        {fixture->ground->revision(), {3}},
        RegionalMovementPort{fixture->volumeLocalEnd, {2}, fixture->links[1].model, 2},
        body,
        landingRevision};
    const auto prepare = [&](const RegionalMovementRequest& request, std::size_t cap) {
        auto built = RegionalMovementWindow::build(provider, request, cap, work, fixture->memory);
        require(built.status == SearchSourceStatus::ready && built.window
                    && built.statistics.residentBytes > 0,
                "native regions are leased under the available allowance");
        auto planned = fixture->plan(std::move(*built.window), work);
        require(planned.plan && planned.plan->advance(512).phase == NavigationPhase::ready
                    && planned.plan->prepared(),
                "mixed window is physically prepared");
        return std::move(planned.plan);
    };
    auto first = prepare(takeoff, capacity);
    auto execution = first->execution({57, 1});
    require(bool(execution), "first guide installs the only execution owner");
    const auto outgoing = execution->regionalResidentBytes();
    auto second = prepare(landing, capacity - outgoing);
    require(second->stageRegional(*execution, permit, capacity) == MovementStatus::ready
                && execution->regionalResidentBytes() > outgoing,
            "both mixed windows are retained until a receipt confirms transfer");
    const auto joint = execution->regionalResidentBytes();

    constexpr std::array models{groundModel, linkModel, airModel, linkModel, groundModel};
    const auto observed = observeJourney(*fixture,
                                         *execution,
                                         fixture->floor.front(),
                                         models,
                                         joinedRevision,
                                         MixedRelay{landingRevision, permit, 3, revoke});
    if (revoke) {
        require(observed.state.position == fixture->airEnd.position + Vec3{0, -.5, 0}
                    && observed.state.velocity == Vec3{} && !observed.state.support
                    && !observed.owner && observed.time == 6,
                "landing revocation ends in a physically observed hover");
    } else {
        require(observed.state == fixture->floor.back() && observed.time == 8
                    && execution->arrival() && execution->arrival()->state == observed.state,
                "native Ground–Volume–Ground completes with observed support at the goal");
    }
    require(execution->regionalResidentBytes() == 0, "terminal receipt releases regional leases");
    execution.reset();
    require(fixture->memory.live == baseline, "only the shared scene remains resident");
    std::printf("mixed-regional outcome=%s time=%.3f joint-lease=%zu\n",
                revoke ? "hover" : "arrival",
                observed.time,
                joint);
}

void integrateAdvance(const Host& host,
                      const MovementCommand& command,
                      MovementObservation& observed) {
    // Independent integration of the declared cubic force. Its Hermite
    // basis and first derivative use the command's physical endpoints.
    const auto& request = command.candidate().request();
    const auto u = command.end() / request.duration;
    const auto u2 = u * u, u3 = u2 * u;
    const auto delta = request.terminal.position - request.initial.position;
    const auto v0 = request.initial.velocity, v1 = request.terminal.velocity;
    const auto p = request.initial.position + delta * (3 * u2 - 2 * u3)
                   + v0 * (request.duration * (u3 - 2 * u2 + u))
                   + v1 * (request.duration * (u3 - u2));
    const auto v = delta * ((6 * u - 6 * u2) / request.duration) + v0 * (3 * u2 - 4 * u + 1)
                   + v1 * (3 * u2 - 2 * u);
    observed.state = {p, v, host.support(p), 0};
    observed.time += command.end() - command.begin();
    if (command.final())
        observed.owner.reset();
}

MovementObservation observeJourney(Fixture& fixture,
                                   MovementExecution& execution,
                                   const MovementState& initial,
                                   std::span<const SourceRevision> models,
                                   std::optional<SourceRevision> regionalRevision,
                                   std::optional<MixedRelay> relay) {
    MovementObservation observed{body, fixture.host.revision(), 1, 0, initial, {}};
    std::size_t phase = 0;
    std::uint64_t sequence = 0;
    std::optional<MovementState> reservedStop;
    const auto airborneStop = [&](MovementState state) {
        // Unit-mass host cancels gravity and decelerates vertically for one
        // time unit. At x=12 the entire body clears the wall and the ground.
        const auto point = state.position - fixture.host.origin;
        require(state == fixture.airEnd && state.velocity == Vec3{0, -1, 0} && point.x > 10 + half
                    && point.y - .5 > half && !state.support,
                "the monotone vertical brake fits at the certified moving air anchor");
        state.position = state.position + state.velocity * .5;
        state.velocity = {};
        return state;
    };
    for (unsigned tick = 0; tick < 96 && execution.report().phase != ExecutionPhase::completed;
         ++tick) {
        const auto next = execution.propose(observed, step);
        require(bool(next.command), "mixed route command");
        const auto& command = *next.command;
        const auto& candidate = command.candidate();
        const auto& request = candidate.request();
        const bool boundary = relay && phase == relay->boundaryPhase;
        const bool crossing = boundary && command.phaseFinal();
        const bool transfer = boundary && command.kind() == MovementCommandKind::transition;
        const auto permit = crossing || transfer ? std::optional(relay->permit) : std::nullopt;
        const auto revision = transfer ? std::optional(relay->incoming) : regionalRevision;
        require(candidate.request().body.value == body.value
                    && candidate.sourceRevision() == observed.source
                    && command.before().version == observed.version
                    && command.sequence() == ++sequence && command.regionalRevision() == revision
                    && command.regionalContinuation() == permit,
                "body and current observation are bound to every command");
        if (crossing) {
            require(!command.final(), "the airborne frontier cannot release authority");
            reservedStop = airborneStop(request.terminal);
        }
        if (transfer) {
            require(reservedStop && observed.state == fixture.airEnd
                        && observed.owner == command.execution(),
                    "the active owner reached the exact permitted airborne frontier");
            if (relay->revoke) {
                const auto resident = execution.regionalResidentBytes();
                require(
                    execution.acknowledge({command.execution(),
                                           command.sequence(),
                                           ExecutionReceiptStatus::declined,
                                           {ExecutionIssue::movementFailure, MovementStatus::stale},
                                           observed})
                                .event
                            == ExecutionEvent::declined
                        && resident > 0 && execution.regionalResidentBytes() == resident,
                    "a revoked landing permit retains both windows and the old authority");
                const auto stop = execution.propose(observed, step);
                require(stop.command && stop.command->kind() == MovementCommandKind::interrupt
                            && stop.command->execution() == observed.owner
                            && stop.command->sequence() == ++sequence,
                        "only the original authority may apply the reserved brake");
                observed.state = airborneStop(observed.state);
                observed.time += 1;
                ++observed.version;
                observed.owner.reset();
                require(observed.state == *reservedStop
                            && execution
                                       .acknowledge({stop.command->execution(),
                                                     stop.command->sequence(),
                                                     ExecutionReceiptStatus::applied,
                                                     {},
                                                     observed})
                                       .event
                                   == ExecutionEvent::interrupted
                            && !execution.arrival() && execution.regionalResidentBytes() == 0,
                        "observed hover settles the interruption and retires both leases");
                return observed;
            }
            regionalRevision = revision;
        }
        const auto resident = execution.regionalResidentBytes();
        if (command.kind() == MovementCommandKind::begin
            || command.kind() == MovementCommandKind::transition) {
            require(phase < models.size() && candidate.modelRevision() == models[phase],
                    "native Ground, explicit link, native Volume, explicit link, native Ground");
            require(observed.state == request.initial
                        && (phase == 0 ? !observed.owner : observed.owner == command.execution()),
                    "canonical state and owner are preserved at the junction");
            if (phase == 2 || phase == 3) {
                const auto expected = phase == 2 ? fixture.airStart : fixture.airEnd;
                require(observed.state == expected && observed.state.velocity != Vec3{},
                        "world anchor preserves nonzero physical velocity");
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
            integrateAdvance(fixture.host, command, observed);
        }
        ++observed.version;
        execution.acknowledge({command.execution(),
                               command.sequence(),
                               ExecutionReceiptStatus::applied,
                               {},
                               observed,
                               {},
                               revision,
                               permit});
        if (transfer)
            require(execution.regionalResidentBytes() > 0
                        && execution.regionalResidentBytes() < resident,
                    "the incoming landing guide owns the only remaining window");
    }
    require(execution.report().phase == ExecutionPhase::completed && phase == models.size()
                && !observed.owner,
            "observed arrival and authority release");
    return observed;
}

std::uint64_t journey(Fixture& fixture, std::string_view algorithm) {
    WorkBudget work(credits);
    auto joined = fixture.join(fixture.links, work);
    require(bool(joined.source), "joined source");
    auto plan = fixture.plan(*joined.source, work, algorithm);
    require(bool(plan.plan), "mixed route planning");
    const auto report = plan.plan->advance(512);
    require(report.search.status == SearchStatus::found && plan.plan->prepared(),
            "one physically prepared mixed route");
    const auto planningWork = work.used();
    auto execution = plan.plan->execution({57, 1});
    require(bool(execution), "one authority for all phases");
    constexpr std::array models{groundModel, linkModel, airModel, linkModel, groundModel};
    const auto observed = observeJourney(fixture, *execution, fixture.floor.front(), models);
    require(observed.state == fixture.floor.back() && observed.time == 8,
            "one complete native ground-volume-ground journey");
    return planningWork;
}

void blockedRoute(Fixture& blocked) {
    WorkBudget work(credits);
    auto source = blocked.join(blocked.links, work);
    require(bool(source.source), "blocked source keeps declared topology");
    auto plan = blocked.plan(*source.source, work, searchAlgorithms::aStar);
    require(plan.plan && plan.plan->advance(512).search.status == SearchStatus::noPath
                && !plan.plan->prepared() && blocked.host.blockedLinks > 0,
            "body collision rejects the explicit launch during search");
}

struct MixedRepairScene {
    Fixture fixture{{}, {.alternateLaunch = true}};
    std::array<MovementSourceLink, 3> links{
        *fixture.alternateLaunch, fixture.links[0], fixture.links[1]};
    const std::array<std::size_t, 3> incoming{2, 1, 0};
    std::optional<JoinedMovementSource> joined;

    JoinedMovementBuild build(std::span<const std::size_t> index, WorkBudget& work) {
        WorkContext context{work, fixture.memory};
        return JoinedMovementSource::buildRevisable({*fixture.ground, {}},
                                                    {*fixture.air, fixture.volume->origin(), {}, 0},
                                                    links,
                                                    index,
                                                    body,
                                                    joinedRevision,
                                                    context);
    }
};

void revisableIndex() {
    MixedRepairScene scene;
    WorkBudget work(credits);
    auto made = scene.build(scene.incoming, work);
    require(bool(made.source), "complete reverse link directory");
    auto& joined = *made.source;
    WorkContext context{work, scene.fixture.memory};
    for (const auto& link : scene.links) {
        const auto presence = joined.presence(link.target, context);
        require(presence.status == SearchSourceStatus::ready && presence.present,
                "joined presence resolves the correct native port");
        struct LinkSink final : MovementTransitionSink {
            std::optional<MovementTransition> result;
            bool offer(const MovementTransition& transition) override {
                if (transition.model->revision() == linkModel)
                    result = transition;
                return true;
            }
        } incoming, outgoing;
        require(joined.incoming(link.target, incoming, context) == SearchSourceStatus::ready
                    && joined.expand(link.from, outgoing, context) == SearchSourceStatus::ready
                    && incoming.result && outgoing.result,
                "both adjacency directions enumerate the crossing");
        const auto row = joined.describe(incoming.result->action, context);
        require(row.transition && incoming.result->from == link.from
                    && incoming.result->target == link.target
                    && outgoing.result->action == incoming.result->action
                    && row.transition->request.initial == incoming.result->request.initial
                    && row.transition->request.terminal == incoming.result->request.terminal,
                "incoming preserves action identity and physical direction");
    }
    const auto absent = joined.presence({std::numeric_limits<std::uint64_t>::max()}, context);
    require(absent.status == SearchSourceStatus::ready && !absent.present,
            "unassigned port tag is absent");
    for (const auto bad : {std::array<std::size_t, 3>{2, 1, 1},
                           std::array<std::size_t, 3>{0, 1, 2},
                           std::array<std::size_t, 3>{2, 1, 3}}) {
        require(scene.build(bad, work).status == SearchSourceStatus::invalid,
                "incomplete, unordered or out-of-range reverse index rejected");
    }
    WorkBudget capped(1 + scene.links.size());
    require(scene.build(scene.incoming, capped).status == SearchSourceStatus::workLimit,
            "index validation charges the existing grant");
    auto staticJoin = scene.fixture.join(scene.links, work);
    struct Sink final : MovementTransitionSink {
        bool offer(const MovementTransition&) override {
            throw std::runtime_error("unsupported incoming exposed partial rows");
        }
    } sink;
    require(staticJoin.source
                && staticJoin.source->incoming(scene.fixture.volumeStart, sink, context)
                       == SearchSourceStatus::unsupported,
            "static join cannot claim complete incoming without the directory");
}

void revisableJourney(std::string_view strategy, bool observeAuthority) {
    auto scene = std::make_shared<MixedRepairScene>();
    auto& fixture = scene->fixture;
    const auto makeWorld = [&](std::uint64_t version, bool blocked) {
        auto host = std::make_shared<Host>(fixture.host.origin, blocked);
        host->version.revision = version;
        return host;
    };
    auto live = makeWorld(1, false);
    const auto config = Fixture::configuration(strategy);
    WorkBudget setup(credits), planning(credits), repair(credits), reopen(credits),
        execution(credits), successorExecution(credits);
    auto built = scene->build(scene->incoming, setup);
    require(bool(built.source), "native joined graph construction");
    scene->joined.emplace(std::move(*built.source));
    auto source = std::shared_ptr<MovementSource>(scene, &*scene->joined);
    IncrementalSearchRegistry registry;
    const auto initial = fixture.floor.front(), goal = fixture.floor.back();
    auto session =
        NavigationBuilder()
            .body(body, live)
            .planning(makeWorld(1, false))
            .configuration(config)
            .search(registry)
            .source(source, {0}, {3})
            .buildSession(
                initial, goal, {joinedRevision, {58, 1}, {59, 1}}, planning, fixture.memory);
    require(bool(session.session), "joined session uses the existing builder");
    auto& navigation = *session.session;
    const auto settle = [&] {
        for (unsigned slice = 0; slice < 512; ++slice) {
            const auto report = navigation.advance(16);
            if (report.phase != NavigationSessionPhase::planning)
                return report;
        }
        throw std::runtime_error("mixed repair did not settle");
    };
    const auto open = settle();
    require(open.phase == NavigationSessionPhase::ready && navigation.prepared()
                && navigation.prepared()->phases().size() == 5,
            "original route runs Ground, crossing, Volume, crossing and Ground");
    constexpr SourceRevision grant{60, 1};
    MovementObservation observation{body, live->revision(), 1, 0, initial, {}};
    std::uint64_t sequence{};
    if (observeAuthority) {
        require(navigation.admit(grant, execution).status == NavigationAdmissionStatus::ready,
                "original route admits one explicit owner");
        const auto begin = navigation.propose(observation, step);
        require(begin && begin->command && begin->command->kind() == MovementCommandKind::begin,
                "begin pending under the initial world");
        sequence = begin->command->sequence();
        require(navigation.acknowledge({grant, sequence, ExecutionReceiptStatus::unknown, {}, {}})
                        ->report.authority
                    == ExecutionAuthority::unknown,
                "unknown receipt leaves original command unresolved");
    }
    const auto changes = [&](std::uint64_t from, std::uint64_t to) {
        WorkBudget publisher(credits);
        const auto& launch = fixture.links.front();
        const std::array changed{launch.from, launch.target};
        auto result = SearchChangeSetBuilder().states(changed).build(
            {58, from}, {58, to}, {changed.size(), 4096}, publisher, fixture.memory);
        require(bool(result.changes), "publisher includes both endpoints of the blocked arc");
        return std::move(*result.changes);
    };
    live->version.revision = 2;
    live->blocked = true;
    auto closed = makeWorld(2, true);
    require(navigation.update(closed, changes(1, 2), {59, 2}, repair).accepted(),
            "physical closure adopts a new snapshot with fixed ports and IDs");
    const auto detour = settle();
    WorkBudget freshWork(credits);
    fixture.host.blocked = true;
    auto fresh = fixture.plan(*source, freshWork, searchAlgorithms::dijkstra);
    require(bool(fresh.plan), "fresh static query opens");
    const auto freshReport = fresh.plan->advance(512);
    require(detour.phase == NavigationSessionPhase::ready && navigation.prepared(),
            "closed passage still has a mixed route");
    require(closed->blockedLinks && detour.search.search.cost > open.search.search.cost
                && navigation.prepared()->phases().front().candidate.request().terminal.position
                       == Vec3{2, 4, 4},
            "closure selects the physically distinct launch");
    require(freshReport.search.cost == detour.search.search.cost && fresh.plan->prepared(),
            "repair cost agrees with a fresh static search");
    if (observeAuthority) {
        require(navigation.pending() && navigation.pending()->sequence() == sequence
                    && navigation.admit({60, 2}, execution).status
                           == NavigationAdmissionStatus::authorityUnresolved,
                "repaired route cannot replace a pending effect");
        ++observation.version;
        observation.owner = grant;
        navigation.acknowledge({grant, sequence, ExecutionReceiptStatus::applied, {}, observation});
        navigation.requestInterruption();
        observation.source = live->revision();
        const auto stop = navigation.propose(observation, step);
        require(stop && stop->command && stop->command->kind() == MovementCommandKind::interrupt
                    && stop->command->execution() == grant,
                "old authority remains the only owner able to stop");
        observation.owner.reset();
        ++observation.version;
        require(navigation
                        .acknowledge({grant,
                                      stop->command->sequence(),
                                      ExecutionReceiptStatus::applied,
                                      {},
                                      observation})
                        ->report.phase
                    == ExecutionPhase::interrupted,
                "release requires a confirmed stop receipt");
        constexpr SourceRevision successor{60, 2};
        require(navigation.admit(successor, successorExecution).status
                    == NavigationAdmissionStatus::ready,
                "the repaired route can acquire authority after the old stop");
        constexpr std::array models{linkModel, airModel, linkModel, groundModel};
        std::size_t phase{};
        for (unsigned tick = 0; tick < 128 && !navigation.arrival(); ++tick) {
            const auto next = navigation.propose(observation, step);
            require(next && next->command && next->command->execution() == successor,
                    "one repaired-route owner controls every phase");
            const auto& command = *next->command;
            if (command.kind() == MovementCommandKind::advance)
                integrateAdvance(*live, command, observation);
            else {
                require((command.kind() == MovementCommandKind::begin
                         || command.kind() == MovementCommandKind::transition)
                            && phase < models.size()
                            && command.candidate().modelRevision() == models[phase]
                            && command.candidate().request().initial == observation.state,
                        "repaired launch, Volume transit and landing preserve physical junctions");
                ++phase;
                observation.owner = successor;
            }
            ++observation.version;
            navigation.acknowledge(
                {successor, command.sequence(), ExecutionReceiptStatus::applied, {}, observation});
        }
        const auto arrival = navigation.arrival();
        require(phase == models.size() && arrival && arrival->state == goal && !arrival->owner,
                "repaired journey reaches the other platform and releases on receipt");
    }
    live->version.revision = 3;
    live->blocked = false;
    require(navigation.update(makeWorld(3, false), changes(2, 3), {59, 3}, reopen).accepted(),
            "explicit reopening keeps the graph domain");
    const auto restored = settle();
    require(restored.phase == NavigationSessionPhase::ready && restored.search.episode == 3
                && restored.source == joinedRevision
                && restored.search.search.cost == open.search.search.cost,
            "reopening restores the optimal route in the original domain");
    WorkBudget foreign(credits);
    auto unrelated =
        SearchChangeSetBuilder().build({77, 1}, {77, 2}, {0, 4096}, foreign, fixture.memory);
    require(unrelated.changes
                && !navigation.update(makeWorld(4, false), *unrelated.changes, {59, 4}, foreign)
                        .accepted()
                && navigation.report().search.episode == 3,
            "a foreign topology cannot be adopted as a revision");
}

void nonCardinalJourney() {
    constexpr Vec3 origin{1024, -2048, 4096};
    Fixture cardinal(origin, {.rotated = true, .inclinedVelocity = true});
    Fixture general(origin, {.nonCardinal = true});
    const auto measured = [](Fixture& fixture) {
        const auto baseline = fixture.memory.live;
        fixture.memory.peak = baseline;
        const auto work = journey(fixture, searchAlgorithms::aStar);
        return std::pair{work, fixture.memory.peak - baseline};
    };
    const auto [cardinalWork, cardinalPeak] = measured(cardinal);
    const auto [generalWork, generalPeak] = measured(general);
    require(cardinal.airStart == general.airStart && cardinal.airEnd == general.airEnd,
            "measure the same canonical anchor positions and velocities");
    std::printf("noncardinal planning_work=%llu/%llu journey_peak=%zu/%zu rotation_bytes=%zu/%zu\n",
                static_cast<unsigned long long>(cardinalWork),
                static_cast<unsigned long long>(generalWork),
                cardinalPeak,
                generalPeak,
                sizeof(CardinalRotation),
                sizeof(RigidRotation));
    Fixture blocked(origin, {.blocked = true, .nonCardinal = true});
    blockedRoute(blocked);
}

void refusals() {
    Fixture blocked({}, {.blocked = true});
    blockedRoute(blocked);
    WorkBudget work(credits);
    Fixture coincident({}, {.coincident = true});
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

    Fixture incomplete({}, {.missing = true});
    auto partial = incomplete.join({}, work);
    require(bool(partial.source), "incomplete geometry retains its source");
    auto missing = incomplete.plan(*partial.source, work, searchAlgorithms::aStar);
    require(missing.plan && missing.plan->advance(512).search.status == SearchStatus::missingData
                && !missing.plan->prepared(),
            "unknown Volume must not become noPath");
}

void revisions() {
    Fixture fixture({1024, -2048, 4096}, {.rotated = true});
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

void axes() {
    using enum CardinalAxis;
    constexpr std::array allAxes{positiveX, negativeX, positiveY, negativeY, positiveZ, negativeZ};
    constexpr Vec3 vector{3, -5, 7};
    unsigned count = 0;
    for (const auto x : allAxes) {
        for (const auto y : allAxes) {
            for (const auto z : allAxes) {
                const auto rotation = CardinalRotation::fromAxes(x, y, z);
                if (!rotation)
                    continue;
                ++count;
                const auto world = rotation->rotate(vector);
                require(rotation->unrotate(world) == vector
                            && dot(world, world) == dot(vector, vector),
                        "cardinal vectors preserve components, norm and exact inverse");
                require(cross(rotation->rotate({1, 0, 0}), rotation->rotate({0, 1, 0}))
                            == rotation->rotate({0, 0, 1}),
                        "every accepted basis is direct");
            }
        }
    }
    require(count == 24, "all and only the 24 cardinal rotations");

    constexpr std::array groundAxes{GroundUpAxis::positiveX,
                                    GroundUpAxis::positiveY,
                                    GroundUpAxis::positiveZ,
                                    GroundUpAxis::negativeX,
                                    GroundUpAxis::negativeY,
                                    GroundUpAxis::negativeZ};
    constexpr std::array expected{Vec3{-5, -3, 7},
                                  Vec3{3, -5, 7},
                                  Vec3{3, -7, -5},
                                  Vec3{5, 3, 7},
                                  Vec3{-3, 5, 7},
                                  Vec3{3, 7, 5}};
    constexpr Vec3 origin{32, -64, 128};
    for (std::size_t i = 0; i < groundAxes.size(); ++i) {
        const GroundFrame frame{origin, groundAxes[i]};
        require(frame.toWorld(vector) == origin + expected[i]
                    && frame.toLocal(origin + expected[i]) == vector,
                "Ground preserves its six established coordinate conventions");
    }
}

void frameErrors() {
    using enum CardinalAxis;
    require(
        !CardinalRotation::fromAxes(positiveX, positiveY, negativeZ)
            && !CardinalRotation::fromAxes(positiveX, negativeX, positiveZ)
            && !CardinalRotation::fromAxes(static_cast<CardinalAxis>(255), positiveY, positiveZ),
        "reflected, duplicate and invalid axes are rejected");
    Fixture fixture;
    WorkBudget work(credits);
    WorkContext context{work, fixture.memory};
    const auto join = [&](Vec3 origin, std::optional<double> error) {
        return JoinedMovementSource::build({*fixture.ground, {}},
                                           {*fixture.air, origin, {}, error},
                                           fixture.links,
                                           body,
                                           joinedRevision,
                                           context);
    };
    require(join({std::numeric_limits<double>::infinity(), 0, 0}, 0).status
                    == SearchSourceStatus::invalid
                && join({}, -1).status == SearchSourceStatus::invalid,
            "nonfinite origins and negative round-trip limits are invalid");
    constexpr Vec3 far{0x1p56, 0, 0};
    auto loose = join(far, std::nullopt);
    auto strict = join(far, 0);
    auto tolerant = join(far, 4);
    require(loose.source && strict.source && tolerant.source,
            "the requested accuracy is checked on each transformed state");
    const auto rejected = strict.source->state(fixture.volumeStart, context);
    const auto permitted = tolerant.source->state(fixture.volumeStart, context);
    require(rejected.status == SearchSourceStatus::numericRange && !rejected.state
                && permitted.state && permitted.state->position.x == far.x
                && loose.source->state(fixture.volumeStart, context).state == permitted.state,
            "a lost component is rejected only when it exceeds the declared limit");

    struct FirstProposal final : MovementTransitionSink {
        std::optional<SearchAction> action;
        bool offer(const MovementTransition& transition) override {
            if (!action)
                action = transition.action;
            return true;
        }
    } accepted, refused;
    require(loose.source->expand(fixture.volumeStart, accepted, context)
                    == SearchSourceStatus::ready
                && accepted.action && loose.source->describe(*accepted.action, context).transition,
            "an emitted action keeps its identity when described");
    require(strict.source->expand(fixture.volumeStart, refused, context)
                    == SearchSourceStatus::numericRange
                && !refused.action
                && strict.source->describe(*accepted.action, context).status
                       == SearchSourceStatus::numericRange,
            "loss of position is propagated consistently through expansion and lookup");
}

void nonCardinalErrors() {
    constexpr auto max = std::numeric_limits<double>::max();
    constexpr auto tiny = std::numeric_limits<double>::denorm_min();
    require(
        !RigidRotation::fromQuaternion(0, {})
            && !RigidRotation::fromQuaternion(std::numeric_limits<double>::infinity(), {})
            && !RigidRotation::fromQuaternion(1, {std::numeric_limits<double>::quiet_NaN(), 0, 0}),
        "reject degenerate and nonfinite quaternion inputs");
    for (const auto scale : {tiny, 1., max / 2}) {
        const auto rotation = RigidRotation::fromQuaternion(2 * scale, {0, scale, 0});
        require(rotation && rotation->rotate({1, 1, 0}) == Vec3{.6, 1, -.8},
                "normalization accepts the same proper rotation at binary64 scale extremes");
    }
    const auto diagonal = RigidRotation::fromQuaternion(-2, {0, -1, 0});
    require(diagonal && diagonal->rotate({1, 1, 0}) == Vec3{.6, 1, -.8},
            "quaternion sign preserves rotation");
    const auto oblique = RigidRotation::fromQuaternion(1, {2, 3, 4});
    // Integer quaternion sandwich q(0,v)q* / |q|², evaluated independently.
    constexpr Vec3 vector{5, -2, 4}, expected{-2. / 3, 20. / 3, 1. / 3};
    require(oblique && (oblique->rotate(vector) - expected).length() < 1e-14
                && (oblique->unrotate(expected) - vector).length() < 1e-14,
            "a rotation with three nonzero axis components preserves the oracle");

    Fixture fixture({1024, -2048, 4096}, {.nonCardinal = true});
    WorkBudget work(credits);
    WorkContext context{work, fixture.memory};
    const auto join =
        [&](Vec3 origin, std::optional<double> position, std::optional<double> velocity) {
            return JoinedMovementSource::build(
                {*fixture.ground, {}},
                {*fixture.air, origin, fixture.volumeRotation, position, velocity},
                fixture.links,
                body,
                joinedRevision,
                context);
        };
    require(join({}, 0, std::nullopt).status == SearchSourceStatus::invalid
                && join({}, std::nullopt, 0).status == SearchSourceStatus::invalid
                && join({}, 0, -1).status == SearchSourceStatus::invalid,
            "general transport requires explicit valid position and velocity bounds");
    auto strictPosition = join({0x1p56, 0, 0}, 0, fixture.velocityError);
    auto strictVelocity = join(fixture.volume->origin(), fixture.positionError, 0);
    require(strictPosition.source && strictVelocity.source,
            "bounds are applied to the values actually transported");
    require(strictPosition.source->state(fixture.volumeEnd, context).status
                    == SearchSourceStatus::numericRange
                && strictVelocity.source->state(fixture.volumeStart, context).status
                       == SearchSourceStatus::numericRange,
            "reject local position loss and velocity error independently");
    struct FirstProposal final : MovementTransitionSink {
        std::optional<SearchAction> action;
        bool offer(const MovementTransition& transition) override {
            if (!action)
                action = transition.action;
            return true;
        }
    } valid, invalid;
    auto source = fixture.join(fixture.links, work);
    require(source.source
                && source.source->expand(fixture.volumeStart, valid, context)
                       == SearchSourceStatus::ready
                && valid.action
                && strictVelocity.source->expand(fixture.volumeStart, invalid, context)
                       == SearchSourceStatus::numericRange
                && !invalid.action
                && strictVelocity.source->describe(*valid.action, context).status
                       == SearchSourceStatus::numericRange,
            "source expansion and action lookup apply the same velocity bound");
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
        } else if (category == "regional") {
            regional();
        } else if (category == "regional-noncardinal") {
            regional(true);
        } else if (category == "regional-relay") {
            regionalRelay(false);
        } else if (category == "regional-revoked") {
            regionalRelay(true);
        } else if (category == "frame") {
            Fixture fixture({1024, -2048, 4096});
            journey(fixture, searchAlgorithms::dijkstra);
        } else if (category == "rotated") {
            constexpr Vec3 origin{1024, -2048, 4096};
            Fixture fixture(origin, {.rotated = true});
            journey(fixture, searchAlgorithms::aStar);
            Fixture blocked(origin, {.blocked = true, .rotated = true});
            blockedRoute(blocked);
        } else if (category == "axes") {
            axes();
        } else if (category == "frame-errors") {
            frameErrors();
        } else if (category == "noncardinal") {
            nonCardinalJourney();
        } else if (category == "noncardinal-errors") {
            nonCardinalErrors();
        } else if (category == "refusals") {
            refusals();
        } else if (category == "revisions") {
            revisions();
        } else if (category == "resources") {
            resources();
        } else if (category == "revisable-index") {
            revisableIndex();
        } else if (category == "revisable-repair") {
            for (const auto strategy :
                 {searchAlgorithms::lpaStar, searchAlgorithms::dStarLite, searchAlgorithms::dStar})
                revisableJourney(strategy, false);
        } else if (category == "revisable-authority") {
            revisableJourney(searchAlgorithms::dStarLite, true);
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
