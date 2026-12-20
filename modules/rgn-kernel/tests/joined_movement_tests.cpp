// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/robot.h>
#include <rgn/mission/robot_regional.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/joined_movement.h>
#include <rgn/planning/regional_geometry_provider.h>
#include <rgn/planning/regional_movement.h>
#include <rgn/planning/volume_movement.h>
#include "support/geometry_executor.h"
#include "support/tracking_resource.h"
#include "support/volume_scene.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <functional>
#include <vector>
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
constexpr std::size_t geometryBytes = 1 << 20;
constexpr RegionalGeometryReservation fixtureReservation{geometryBytes, 4096};
const GroundBuildLimits groundDetailLimits{geometryBytes, geometryBytes, 4096};
constexpr VolumeBuildLimits volumeDetailLimits{geometryBytes, geometryBytes, geometryBytes};
const GroundMovementSettings groundSettings{2, .5};
const GroundMovementLimits groundLimits{128, 1 << 18};
constexpr VolumeMovementLimits airLimits{1 << 18, 1 << 18, 128};

void require(bool valid, const char* message) {
    if (!valid)
        throw std::runtime_error(message);
}

struct Host final : GroundStateSampler, MovementWorld {
    Vec3 origin;
    SourceRevision version{53, 1};
    bool blocked;
    std::size_t blockedLinks{};
    MovementBody acceptedBody{body};
    std::uint64_t poseToken{};
    std::optional<SourceRevision> transferOverride;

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
        if (floor && !sink.offer({p, {}, floor, poseToken}))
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
        if (request.body.value != acceptedBody.value || request.initial.hostState != poseToken
            || request.terminal.hostState != poseToken)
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
        } else if (candidate.modelRevision() == linkModel
                   || candidate.modelRevision() == transferOverride) {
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
        if (poseToken) {
            const auto midpoint = trajectory.sample(trajectory.duration() / 2);
            if (midpoint.status != MovementStatus::ready)
                return answer(midpoint.status);
            if (midpoint.sample.hostState != poseToken)
                return answer(MovementStatus::unsupported, MovementRefusal::capability);
        }
        // The opaque pose selects a fixed host box with half-extents (3/8, 1/4,
        // 1/8) rotated about Y with cos=3/5 and sin=4/5. Round both horizontal
        // extents up to 3/8 for the conservative whole-interval proof.
        const auto extent = poseToken ? Vec3{.375, half, .375} : Vec3{half, half, half};
        const auto low = swept.bounds->minimum() - origin - extent;
        const auto high = swept.bounds->maximum() - origin + extent;
        // The enclosure covers the entire axis-aligned body. The floor allows
        // contact but never penetration. Arithmetic tolerance matches the
        // fixture's bounded coordinates and independent observation tolerances.
        if (low.y < -1e-7 || box(low, high).overlaps(box({6, 0, 0}, {10, 2, 8})))
            return answer(MovementStatus::refused, MovementRefusal::collision);
        if (blocked && box(low, high).overlaps(box({3.5, 1.5, 3.5}, {4.5, 2, 4.5}))) {
            if (candidate.modelRevision() == linkModel
                || candidate.modelRevision() == transferOverride)
                ++blockedLinks;
            return answer(MovementStatus::refused, MovementRefusal::collision);
        }
        return answer(MovementStatus::ready);
    }
};

MovementBuilder declaredModel(EndpointSupport support, double maximumDuration) {
    return MovementBuilder()
        .kinematics({24, 64, 16, maximumDuration}, MovementMetric::spatial)
        .objective({1, 0, 0})
        .contacts(support == EndpointSupport::required ? MovementContact::continuousSupport
                                                       : MovementContact::endpointSupport,
                  support)
        .velocityTransfer(std::nullopt)
        .controlAcceleration(72);
}
std::shared_ptr<const MovementModel>
model(SourceRevision revision, EndpointSupport support, double maximumDuration = 2) {
    auto result = declaredModel(support, maximumDuration).build(revision);
    require(bool(result.model), "declared movement model");
    return std::move(result.model);
}

enum class VolumeFrame {
    common,
    cardinal,
    yaw,
    oblique
};

struct SceneVariant {
    bool blocked{}, missing{}, coincident{};
    VolumeFrame frame{VolumeFrame::common};
    bool inclinedVelocity{}, alternateLaunch{}, orientedBody{};
};

GroundBuildResult buildSceneGround(Vec3 origin,
                                   SourceRevision revision,
                                   WorkBudget& work,
                                   std::pmr::memory_resource& memory) {
    const GroundFrame frame{origin, GroundUpAxis::positiveY};
    std::array<Triangle, 4> triangles;
    for (std::size_t index = 0; index < 2; ++index) {
        const double x = 10. * static_cast<double>(index);
        const auto a = origin + Vec3{x, 0, 0}, b = origin + Vec3{x, 0, 8};
        const auto c = origin + Vec3{x + 6, 0, 8}, d = origin + Vec3{x + 6, 0, 0};
        triangles[index * 2] = {a, b, c};
        triangles[index * 2 + 1] = {a, c, d};
    }
    return RecastGroundBuilder().build({triangles, frame, box({-1, -1, -1}, {17, 2, 9}), revision},
                                       {.5, .25, 1, .25, .25, 45, 1.3F, 12, 0, 0, 6, .0001},
                                       groundDetailLimits,
                                       work,
                                       memory);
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
    const std::array<double, 1> groundTime{1}, airTime{2};
    const std::array<MovementChoice, 1> groundChoices{
        MovementChoice{model(groundModel, EndpointSupport::required), 3, groundTime}};
    const std::array<MovementChoice, 1> airChoices{
        MovementChoice{model(airModel, EndpointSupport::forbidden), 12, airTime}};
    std::array<VolumeMovementVariant, 1> variants;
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
        if (variant.orientedBody) {
            host.poseToken = 1;
            for (auto& state : floor)
                state.hostState = host.poseToken;
            airStart.hostState = host.poseToken;
            airEnd.hostState = host.poseToken;
        }
        if (variant.frame == VolumeFrame::yaw || variant.frame == VolumeFrame::oblique
            || variant.inclinedVelocity) {
            airStart.velocity = {0.6, 1, -0.8};
            airEnd.velocity = {0.6, -1, -0.8};
        }
        WorkBudget setup(credits);
        auto builtMesh = buildSceneGround(origin, {54, 1}, setup, memory);
        require(bool(builtMesh.mesh), "native Ground mesh");
        mesh = std::move(builtMesh.mesh);
        auto builtGround = buildGroundMovementSource(*mesh,
                                                     host,
                                                     groundChoices,
                                                     body,
                                                     groundSettings,
                                                     groundLimits,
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
        if (variant.frame == VolumeFrame::cardinal) {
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
        } else if (variant.frame == VolumeFrame::yaw) {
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
        } else if (variant.frame == VolumeFrame::oblique) {
            const auto rotation = RigidRotation::fromQuaternion(1, {2, 3, 4});
            require(rotation.has_value(), "the oblique frame is a proper rotation");
            volumeRotation = *rotation;
            volumeOrigin = origin + Vec3{4, 4, 4};
            localBounds = box({-8, -8, -8}, {8, 10, 10});
            // Integer quaternion sandwich q*(0,v)q / 30 for world-to-local.
            // Apply it independently to the chord (8,0,0) and both velocities.
            localStart.position = {};
            localEnd.position = {-16. / 3, 16. / 15, 88. / 15};
            localStart.velocity = {0, -1, 1};
            localEnd.velocity = {-4. / 3, -1. / 3, -1. / 3};
            positionError = 1e-10;
            velocityError = 1e-12;
        }
        auto builtVolume = SparseVolumeBuilder().build(geometry,
                                                       {localBounds, volumeOrigin, {55, 1}},
                                                       VolumeSettings(3),
                                                       volumeDetailLimits,
                                                       setup,
                                                       memory);
        require(bool(builtVolume.volume), "native Volume geometry");
        volume = std::move(builtVolume.volume);
        variants[0] = {{}, host.poseToken};
        auto builtAir = buildVolumeMovementSource(*volume,
                                                  localStart,
                                                  localEnd,
                                                  variants,
                                                  airChoices,
                                                  body,
                                                  airLimits,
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

    bool matchesPort(const MovementState& observed, const MovementState& expected) const {
        return (observed.position - expected.position).length() <= positionError.value_or(0)
               && (observed.velocity - expected.velocity).length() <= velocityError.value_or(0)
               && observed.support == expected.support && observed.hostState == expected.hostState;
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

struct MixedGeometryBuilder final : RegionalGeometryBuilder {
    explicit MixedGeometryBuilder(const Fixture& fixture)
        : groundOrigin(fixture.host.origin), volumeOrigin(fixture.volume->origin()),
          volumeBounds(fixture.volume->bounds()), classifier(fixture.geometry) {}

    RegionalGeometryProduct build(const RegionalGeometryKey& key,
                                  RegionalGeometryReservation reservation,
                                  WorkBudget& work,
                                  std::pmr::memory_resource& memory) override {
        using Status = SearchSourceStatus;
        if (reservation.maximumExternalBytes < fixtureReservation.maximumExternalBytes)
            return {Status::memoryLimit, {}};
        ++builds;
        if (key.domain == NavigationSourceDomain::ground) {
            auto built = buildSceneGround(groundOrigin, key.region, work, memory);
            return built.mesh ? RegionalGeometryProduct{Status::ready, std::move(built.mesh)}
                              : RegionalGeometryProduct{Status::invalid, {}};
        }
        auto built = SparseVolumeBuilder().build(classifier,
                                                 {volumeBounds, volumeOrigin, key.region},
                                                 VolumeSettings(3),
                                                 volumeDetailLimits,
                                                 work,
                                                 memory);
        return built.volume ? RegionalGeometryProduct{Status::ready, std::move(built.volume)}
                            : RegionalGeometryProduct{Status::invalid, {}};
    }

    Vec3 groundOrigin, volumeOrigin;
    Aabb volumeBounds;
    rgn_tests::BoxVolumeGeometry classifier;
    std::size_t builds{};
};

struct MixedGeometryDescription final : RegionalGeometryDescriptionSource, GroundStateSampler {
    explicit MixedGeometryDescription(Fixture& fixture)
        : fixture(fixture), ground{fixture.host.revision(),
                                   fixture.ground->revision(),
                                   {59, 1},
                                   NavigationSourceDomain::ground},
          volume{fixture.host.revision(),
                 fixture.air->revision(),
                 {59, 1},
                 NavigationSourceDomain::volume} {}

    SourceRevision revision() const noexcept override {
        return ground.region;
    }

    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t polygon,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        return fixture.host.sample(mesh, polygon, local, sink, context);
    }

    RegionalGeometryDescriptionResult describe(SourceRevision key,
                                               const NavigationConfiguration* selection,
                                               WorkContext& context) override {
        using Status = SearchSourceStatus;
        const auto origin = fixture.host.origin;
        const auto bounds = box(origin - Vec3{1, 1, 1}, origin + Vec3{17, 9, 9});
        if (key == ground.region)
            return {
                Status::ready,
                RegionalGeometryDescription{
                    ground,
                    bounds,
                    RegionalGroundPreparation{*this, fixture.floor, groundSettings, groundLimits},
                    {},
                    {},
                    {},
                    {},
                    selection ? std::span<const MovementChoice>{} : fixture.groundChoices,
                    selection ? groundKeys : std::nullopt}};
        if (key != volume.region)
            return {Status::missingData, {}};
        const auto entry = fixture.air->state(fixture.volumeLocalStart, context);
        if (entry.status != Status::ready)
            return {entry.status, {}};
        const auto exit = fixture.air->state(fixture.volumeLocalEnd, context);
        if (exit.status != Status::ready)
            return {exit.status, {}};
        if (!entry.state || !exit.state)
            return {Status::invalid, {}};
        return {
            Status::ready,
            RegionalGeometryDescription{
                volume,
                bounds,
                RegionalVolumePreparation{*entry.state, *exit.state, fixture.variants, airLimits},
                fixture.volume->origin(),
                fixture.volumeRotation,
                fixture.positionError,
                fixture.velocityError,
                selection ? std::span<const MovementChoice>{} : fixture.airChoices,
                selection ? volumeKeys : std::nullopt}};
    }

    Fixture& fixture;
    RegionalGeometryKey ground, volume;
    std::optional<std::span<const std::string_view>> groundKeys, volumeKeys;
};

struct MixedRegionalStreaming {
    explicit MixedRegionalStreaming(Fixture& fixture)
        : description(fixture), builder(std::make_shared<MixedGeometryBuilder>(fixture)),
          quota(std::make_shared<QuotaResource>(3 * geometryBytes, memory)), cache(quota, 2),
          executor(2),
          stream(cache, executor, builder, {2, 2, 1, fixtureReservation, credits}, memory),
          provider(cache, description, body) {}

    void prepare(const RegionalMovementRequest& request, Fixture& fixture) {
        using Status = SearchSourceStatus;
        constexpr std::size_t capacity = 1 << 16;
        WorkBudget probe(credits);
        const auto tryWindow = [&] {
            return RegionalMovementWindow::build(
                provider, request, capacity, probe, fixture.memory);
        };
        const auto cold = tryWindow();
        require(cold.status == Status::missingData
                    && cold.missingRegion == description.ground.region,
                "mixed cold window requests exact Ground detail");
        const std::array corridor{description.volume};
        const std::array first{RegionalStreamingObservation{description.ground, corridor}};
        require(stream.advance(first, {1, 1, 1}, work).submitted == 1
                    && executor.queued.front()->key() == description.ground,
                "missing Ground detail precedes Volume prefetch");
        executor.finish(0);
        const auto prefetched = stream.advance(first, {1, 1, 2}, work);
        require(prefetched.submitted == 1 && prefetched.published == 1
                    && executor.queued.front()->key() == description.volume,
                "same cache publishes Ground and prefetches matching Volume");
        const auto pending = tryWindow();
        require(pending.status == Status::missingData
                    && pending.missingRegion == description.volume.region,
                "pending Volume retains its missing-region identity even if Ground is resident");
        executor.finish(0);
        const std::array second{RegionalStreamingObservation{description.volume, {}}};
        require(stream.advance(second, {0, 1, 3}, work).published == 1
                    && cache.residence().reservedBytes == 0,
                "only publication makes the mixed window usable");
    }

    rgn_tests::TrackingResource memory;
    MixedGeometryDescription description;
    std::shared_ptr<MixedGeometryBuilder> builder;
    std::shared_ptr<QuotaResource> quota;
    RegionalGeometryCache cache;
    rgn_tests::FixtureGeometryExecutor executor;
    RegionalGeometryStreaming stream;
    RegionalGeometryMovementProvider provider;
    WorkBudget work{credits};
};

struct MixedRelay {
    SourceRevision incoming, permit;
    std::size_t boundaryPhase;
    bool revoke;
};

template <class Driver>
MovementObservation observeJourney(Fixture&,
                                   Driver&,
                                   const MovementState&,
                                   std::span<const SourceRevision>,
                                   std::optional<SourceRevision> = {},
                                   std::optional<MixedRelay> = {});

void regional(VolumeFrame frame = VolumeFrame::cardinal) {
    auto fixture = std::make_shared<Fixture>(Vec3{1024, -2048, 4096}, SceneVariant{.frame = frame});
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
    if (frame != VolumeFrame::cardinal)
        std::printf("%s regional load=%zu peak=%zu control=%zu work=%llu\n",
                    frame == VolumeFrame::oblique ? "oblique" : "noncardinal",
                    built.statistics.residentBytes,
                    built.statistics.peakBytes,
                    built.statistics.controlBytes,
                    static_cast<unsigned long long>(built.statistics.work));
    const auto& endpoints = built.window->endpoints();
    require(endpoints.request.initial == fixture->floor.front()
                && fixture->matchesPort(endpoints.request.terminal, fixture->airEnd),
            "native frames preserve canonical body state");
    auto plan = fixture->plan(std::move(*built.window), work);
    require(plan.plan && plan.plan->advance(512).search.status == SearchStatus::found
                && plan.plan->prepared(),
            "physical regional path found");
    const auto phases = plan.plan->prepared()->phases();
    require(phases.size() == 3 && phases[1].candidate.modelRevision() == linkModel
                && fixture->matchesPort(phases[1].candidate.request().terminal, fixture->airStart)
                && phases[2].candidate.request().initial == phases[1].candidate.request().terminal,
            "native regions connect at the declared nonzero world velocity");
    auto execution = plan.plan->execution({57, 1});
    require(bool(execution), "native passage transfers its regional lease");
    constexpr std::array models{groundModel, linkModel, airModel};
    const auto observed =
        observeJourney(*fixture, *execution, fixture->floor.front(), models, joinedRevision);
    require(fixture->matchesPort(observed.state, fixture->airEnd) && observed.time == 5
                && execution->arrival() && execution->arrival()->state == observed.state,
            "native crossing reports the actual airborne terminal state");
}

// The same two windows feed the manual fixture and Robot. The graph exposes
// only stable anchors and the two host-defined links between domains.
struct RelayTopology final : RegionalRouteTopology {
    using Status = SearchSourceStatus;
    std::array<RegionalMovementRequest, 2> windows;
    RelayTopology(const RegionalMovementRequest& first, const RegionalMovementRequest& second)
        : windows{first, second} {}
    SourceRevision revision() const noexcept override {
        return {70, 1};
    }
    SearchEvaluation evaluate(SearchState state, WorkContext&) override {
        return {state.value <= 2 ? Status::ready : Status::invalid, state.value == 2, 0};
    }
    Status expand(SearchState state, SearchTransitionSink& sink, WorkContext&) override {
        if (state.value < 2)
            (void)sink.offer({{state.value + 1}, {1}, 1, 0});
        return Status::ready;
    }
    RegionalRouteAnchor anchor(SearchState state, WorkContext&) override {
        if (state.value > 2)
            return {Status::invalid, {}};
        return {Status::ready,
                state.value == 0 ? windows.front().initial : windows[state.value - 1].terminal};
    }
    RegionalRouteLink
    link(SearchState from, SearchState to, SearchAction action, WorkContext&) override {
        if (from.value >= 2 || to.value != from.value + 1 || action != SearchAction{1})
            return {Status::invalid, {}};
        return {Status::ready, windows[from.value].port};
    }
};
struct RelayHost final : RobotHost {
    std::shared_ptr<Fixture> scene;
    std::shared_ptr<RobotRegionalRoute> route;
    MixedRelay relay{};
    MissionActionTicket ticket{};
    std::size_t permits{};
    ConditionReading read(PredicateId, const MissionObservationView&, WorkContext&) override {
        return {DecisionStatus::ready, ConditionTruth::trueValue};
    }
    RobotNavigationInput
    resolveNavigation(const MissionActionOrder& order, MovementBody actor, WorkContext&) override {
        require(actor.value == body.value && order.input == MissionValue{std::int64_t(2)},
                "one mixed destination");
        ticket = order.ticket;
        return {
            DecisionStatus::ready,
            RobotNavigationRequest{{scene, &scene->host},
                                   {},
                                   {body, scene->host.revision(), 1, 0, scene->floor.front(), {}},
                                   {scene->floor.front(), {}},
                                   {scene->floor.back(), {}},
                                   {joinedRevision, route->topology->revision(), {71, 1}},
                                   57,
                                   {},
                                   route}};
    }
    bool permitRegional(const RobotRegionalHandoff& handoff,
                        RobotRegionalPermit& reply,
                        WorkContext&) override {
        require(handoff.ticket == ticket && handoff.current == joinedRevision
                    && handoff.successor == relay.incoming && handoff.frontier == scene->airEnd
                    && !handoff.renewal,
                "reserve the moving airborne frontier for the same action");
        ++permits;
        reply = {handoff, relay.permit};
        return true;
    }
};

// Adapt only the poll and receipt calls so both paths use the same physical
// integrator, owner checks, airborne braking proof and command assertions.
struct RelayDriver {
    RobotJourney& journey;
    WorkContext& context;
    RobotJourneyStep propose(const MovementObservation& observed, double dt) {
        for (unsigned i = 0; i < 32 && !journey.finished(); ++i) {
            auto result = journey.tick({}, observed, dt, context);
            if (result.command)
                return result;
        }
        throw std::runtime_error("mixed Robot did not produce its next command");
    }
    ExecutionUpdate acknowledge(const ExecutionReceipt& receipt) {
        return journey.receiveMovement(receipt, context.work).update.value();
    }
    std::size_t regionalResidentBytes() const {
        return journey.navigation().value().regional.value().residentBytes;
    }
    auto report() const {
        return journey.navigation()
            .value_or(RobotNavigationStatus{})
            .execution.value_or(ExecutionReport{});
    }
    auto arrival() const {
        return journey.arrival();
    }
};

void robotRelay(std::shared_ptr<Fixture> fixture,
                std::shared_ptr<RegionalMovementProvider> provider,
                const RegionalMovementRequest& takeoff,
                const RegionalMovementRequest& landing,
                MixedRelay relay,
                std::span<const SourceRevision> models,
                const MovementObservation& expected,
                std::size_t capacity) {
    auto host = std::make_shared<RelayHost>();
    host->scene = fixture;
    host->relay = relay;
    host->route = std::make_shared<RobotRegionalRoute>(
        RobotRegionalRoute{std::make_shared<RelayTopology>(takeoff, landing),
                           provider,
                           {0},
                           {2},
                           {capacity, capacity},
                           0,
                           1,
                           step,
                           step});
    WorkBudget grant(credits);
    WorkContext context{grant, fixture->memory};
    RobotJourneyLimits limits{
        {{2, 1 << 16, 1 << 16, 0, 0}, 1 << 22, 1, 1 << 16, credits, credits, 512},
        16384,
        32768,
        8192};
    auto opened = RobotBuilder(51, body)
                      .usingProfile({Fixture::configuration(searchAlgorithms::aStar), {}})
                      .regional(std::make_shared<SearchRegistry>())
                      .host(host)
                      .navigateTo(std::int64_t(2), limits, context);
    auto& journey = opened.journey.value();
    RelayDriver driver{journey, context};
    const auto observed =
        observeJourney(*fixture, driver, fixture->floor.front(), models, joinedRevision, relay);
    for (unsigned tick = 0; tick < 8 && !journey.finished(); ++tick)
        require(!journey.tick({}, observed, step, context).command,
                "no extra command while settling the mixed mission");
    const auto status = journey.navigation().value();
    require(journey.finished() && status.ticket == host->ticket && host->permits == 1
                && status.regional.value().confirmedTransfers == std::size_t(!relay.revoke)
                && driver.regionalResidentBytes() == 0 && observed.state == expected.state
                && observed.time == expected.time && observed.version == expected.version
                && !observed.owner
                && (relay.revoke ? journey.stopped().has_value()
                                       && journey.phase() == RobotJourneyPhase::failed
                                 : journey.arrival().has_value()
                                       && journey.phase() == RobotJourneyPhase::arrived),
            "manual and Robot agree on physical arrival or observed hover and release");
}

void regionalRelay(bool revoke, bool streamed = false) {
    auto fixture = std::make_shared<Fixture>(Vec3{1024, -2048, 4096},
                                             SceneVariant{.frame = VolumeFrame::cardinal});
    std::shared_ptr<MixedRegionalStreaming> streaming;
    std::shared_ptr<RegionalMovementProvider> provider;
    if (streamed) {
        streaming = std::make_shared<MixedRegionalStreaming>(*fixture);
        provider = {streaming, &streaming->provider};
    } else {
        provider = std::make_shared<RegionalProvider>(fixture);
    }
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
    if (streaming)
        streaming->prepare(takeoff, *fixture);
    const auto prepare = [&](const RegionalMovementRequest& request, std::size_t cap) {
        auto built = RegionalMovementWindow::build(*provider, request, cap, work, fixture->memory);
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
    robotRelay(fixture,
               provider,
               takeoff,
               landing,
               {landingRevision, permit, 3, revoke},
               models,
               observed,
               capacity);
    require(fixture->memory.live == baseline, "only the shared scene remains resident");
    if (streaming) {
        const std::array corridor{streaming->description.volume};
        const std::array observations{
            RegionalStreamingObservation{streaming->description.ground, corridor}};
        const auto warm = streaming->stream.advance(observations, {2, 1, 4}, streaming->work);
        const auto residence = streaming->cache.residence();
        require(warm.status == SearchSourceStatus::ready && warm.resident == 2
                    && warm.submitted == 0 && streaming->builder->builds == 2
                    && residence.peakBytes <= streaming->quota->limit(),
                "both windows reuse the same two resident geometries after transfer or stop");
        std::printf("mixed-stream geometry_builds=%zu cache_peak=%zu cache_resident=%zu "
                    "construction_ticks=2 owner_work=%llu plan_work=%llu\n",
                    streaming->builder->builds,
                    residence.peakBytes,
                    residence.residentBytes,
                    static_cast<unsigned long long>(streaming->work.used()),
                    static_cast<unsigned long long>(work.used()));
    }
    std::printf("mixed-regional outcome=%s time=%.3f joint-lease=%zu\n",
                revoke ? "hover" : "arrival",
                observed.time,
                joint);
}

void regionalStreamedProfile() {
    using Status = SearchSourceStatus;
    Fixture fixture(Vec3{1024, -2048, 4096}, SceneVariant{.frame = VolumeFrame::cardinal});
    MixedRegionalStreaming streaming(fixture);
    const RegionalMovementRequest takeoff{
        {streaming.description.ground.region, {0}},
        {streaming.description.volume.region, fixture.volumeLocalEnd},
        RegionalMovementPort{{1}, fixture.volumeLocalStart, fixture.links[0].model, 2},
        body,
        joinedRevision};
    streaming.prepare(takeoff, fixture);

    constexpr std::array<std::string_view, 3> keys{"surface", "space", "transfer"};
    const std::array<double, 1> transferTime{2};
    const std::array<MovementCatalogueInput, 3> entries{{
        {keys[0], groundModel, fixture.groundChoices[0].model, {3, fixture.groundTime}},
        {keys[1], airModel, fixture.airChoices[0].model, {12, fixture.airTime}},
        {keys[2], linkModel, fixture.links[0].model, {0, transferTime}},
    }};
    WorkBudget work(credits);
    constexpr MovementCatalogueLimits catalogueLimits{8, 1024, 16, 1 << 20};
    const auto catalogue = MovementCatalogueBuilder().entries(entries).build(
        {61, 1}, catalogueLimits, work, fixture.memory);
    require(bool(catalogue.catalogue), "regional profile uses declared models");
    const auto settings = Fixture::configuration(searchAlgorithms::aStar).values();
    const auto profile = NavigationConfigurationBuilder()
                             .common(settings, {61, 2})
                             .requestPolicy({})
                             .movements(*catalogue.catalogue, keys, {61, 3})
                             .movementRequestPolicy({})
                             .resolve({61, 4}, {256, catalogueLimits}, work, fixture.memory);
    require(bool(profile.configuration), "mixed movement selection resolves");
    streaming.description.groundKeys = std::span(keys).first(1);
    streaming.description.volumeKeys = std::span(keys).subspan(1, 1);

    SearchRegistry search;
    RegionalMovementStatistics statistics;
    auto plan =
        NavigationBuilder()
            .body(body, fixture.host)
            .configuration(*profile.configuration)
            .search(search)
            .buildRegional(streaming.provider, takeoff, 1 << 16, work, fixture.memory, statistics);
    require(plan.plan && plan.plan->advance(512).phase == NavigationPhase::ready
                && plan.plan->prepared(),
            "public regional terminal uses the selected per-region models");
    const auto phases = plan.plan->prepared()->phases();
    require(phases.size() == 3 && phases[0].candidate.modelRevision() == groundModel
                && phases[1].candidate.modelRevision() == linkModel
                && phases[2].candidate.modelRevision() == airModel
                && streaming.builder->builds == 2,
            "the physical phases use exactly the catalogue subset and two cached geometries");

    const auto ground = streaming.description.ground.region;
    const std::array duplicates{keys[0], keys[0]};
    streaming.description.groundKeys = std::span(duplicates);
    require(
        streaming.provider.loadSelected(ground, *profile.configuration, work, fixture.memory).status
            == Status::invalid,
        "duplicate movements do not publish a private source");
    const std::array<std::string_view, 1> foreign{"foreign"};
    streaming.description.groundKeys = std::span(foreign);
    require(
        streaming.provider.loadSelected(ground, *profile.configuration, work, fixture.memory).status
                == Status::unsupported
            && streaming.builder->builds == 2,
        "a recipe cannot escape its resolved profile");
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
    observed.state = {p, v, host.support(p), host.poseToken};
    observed.time += command.end() - command.begin();
    if (command.final())
        observed.owner.reset();
}

template <class Driver>
MovementObservation observeJourney(Fixture& fixture,
                                   Driver& execution,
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
                require(fixture.matchesPort(observed.state, expected)
                            && observed.state.velocity != Vec3{},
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
    Fixture cardinal(origin, {.frame = VolumeFrame::cardinal, .inclinedVelocity = true});
    Fixture general(origin, {.frame = VolumeFrame::yaw});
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
    {
        Fixture oblique(origin, {.frame = VolumeFrame::oblique});
        const auto [obliqueWork, obliquePeak] = measured(oblique);
        require(cardinal.airStart == oblique.airStart && cardinal.airEnd == oblique.airEnd,
                "the oblique frame preserves both physical port targets");
        std::printf("oblique planning_work=%llu journey_peak=%zu\n",
                    static_cast<unsigned long long>(obliqueWork),
                    obliquePeak);
    }
    for (const auto frame : {VolumeFrame::yaw, VolumeFrame::oblique}) {
        Fixture blocked(origin, {.blocked = true, .frame = frame});
        blockedRoute(blocked);
    }
    Fixture oriented(origin, {.frame = VolumeFrame::oblique, .orientedBody = true});
    require(oriented.airStart.hostState != 0 && oriented.airEnd.hostState != 0,
            "explicit host pose at both oblique ports");
    journey(oriented, searchAlgorithms::aStar);
    Fixture blockedPose(origin,
                        {.blocked = true, .frame = VolumeFrame::oblique, .orientedBody = true});
    blockedRoute(blockedPose);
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
    Fixture fixture({1024, -2048, 4096}, {.frame = VolumeFrame::cardinal});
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

    Fixture fixture({1024, -2048, 4096}, {.frame = VolumeFrame::yaw});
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
// Fault injection at the external-model boundary; the valid initial model is
// unchanged mathematically. Only its declared version changes during acquire.
struct EpochModel final : MovementModel {
    std::shared_ptr<const MovementModel> base;
    SourceRevision version;
    explicit EpochModel(std::shared_ptr<const MovementModel> model)
        : base(std::move(model)), version(base->revision()) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementPrediction
    predict(const MovementRequest& request, Vec3 gravity, WorkContext& context) const override {
        return base->predict(request, gravity, context);
    }
    MovementSampleResult
    sample(const MovementCandidate& candidate, double time, WorkContext& context) const override {
        return base->sample(candidate, time, context);
    }
    MovementBoundsResult bounds(const MovementCandidate& candidate,
                                double first,
                                double last,
                                WorkContext& context) const override {
        return base->bounds(candidate, first, last, context);
    }
};
struct NativeSamplers final : GroundSamplerProvider {
    std::shared_ptr<Host> first, second;
    std::function<void(WorkContext&)> callback;
    std::size_t calls{};
    GroundSamplerAcquisition acquire(MovementBody requested, WorkContext& context) override {
        ++calls;
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (callback)
            callback(context);
        if (requested.value == first->acceptedBody.value)
            return {SearchSourceStatus::ready, first};
        if (second && requested.value == second->acceptedBody.value)
            return {SearchSourceStatus::ready, second};
        return {SearchSourceStatus::unsupported, {}};
    }
};
struct NativeSetup {
    rgn_tests::TrackingResource memory;
    std::shared_ptr<Fixture> scene;
    std::shared_ptr<Host> world, otherWorld;
    std::shared_ptr<NativeSamplers> samplers;
    std::shared_ptr<SearchRegistry> registry = std::make_shared<SearchRegistry>();
    std::shared_ptr<IncrementalSearchRegistry> repairRegistry =
        std::make_shared<IncrementalSearchRegistry>();
    std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
    std::array<std::string_view, 1> groundKeys{"surface"}, volumeKeys{"space"};
    std::vector<NavigationSourcePort> ports;
    std::vector<NavigationSourceTransfer> transfers;
    explicit NativeSetup(Vec3 origin = {}, SceneVariant variant = {})
        : scene(std::make_shared<Fixture>(origin, variant)),
          world(std::make_shared<Host>(origin, variant.blocked)),
          otherWorld(std::make_shared<Host>(origin, false)),
          samplers(std::make_shared<NativeSamplers>()) {
        // Sampling geometry/policy stays immutable when live collision epochs
        // change. A planning snapshot is a separate owner as well.
        samplers->first = std::shared_ptr<Host>(scene, &scene->host);
        otherWorld->acceptedBody = {42};
        samplers->second = std::make_shared<Host>(origin, false);
        samplers->second->acceptedBody = {42};
        WorkBudget work(credits);
        WorkContext context{work, memory};
        const auto from = scene->air->state(scene->volumeLocalStart, context);
        const auto to = scene->air->state(scene->volumeLocalEnd, context);
        require(from.state && to.state, "fixture local Volume ports");
        ports = {{NavigationSourceDomain::ground, scene->floor[1]},
                 {NavigationSourceDomain::volume, *from.state},
                 {NavigationSourceDomain::volume, *to.state},
                 {NavigationSourceDomain::ground, scene->floor[2]}};
        transfers = {{0, 1, "transfer", 2},
                     {1, 0, "transfer", 2},
                     {2, 3, "transfer", 2},
                     {3, 2, "transfer", 2}};
        if (variant.frame == VolumeFrame::common) {
            auto extra = scene->airStart;
            extra.position = origin + Vec3{2, 4, 4};
            extra.velocity = {};
            extra.position = extra.position - scene->volume->origin();
            ports.push_back({NavigationSourceDomain::ground, scene->floor[0]});
            ports.push_back({NavigationSourceDomain::volume, extra});
            transfers.push_back({4, 5, "transfer", 4});
            transfers.push_back({5, 4, "transfer", 4});
        }
    }
    NavigationSourceComposition input() const {
        return {NavigationGroundDomain{std::shared_ptr<const GroundMesh>(scene, scene->mesh.get()),
                                       samplers,
                                       {2, .5},
                                       {128, 1 << 18},
                                       groundKeys},
                NavigationVolumeDomain{std::shared_ptr<const Volume>(scene, scene->volume.get()),
                                       variants,
                                       {1 << 18, 1 << 18, 128},
                                       volumeKeys,
                                       scene->volume->origin(),
                                       scene->volumeRotation,
                                       scene->positionError,
                                       scene->velocityError},
                ports,
                transfers,
                NavigationSourceDomain::ground,
                NavigationSourceDomain::ground,
                {16, 16, 16, 1024, 1 << 21, 1 << 20}};
    }
    NavigationProfile profile(bool overrideCost = false,
                              std::optional<NavigationRoutingDomains> domains = {},
                              const SteeringProgram* program = nullptr,
                              bool partialPermit = false) {
        WorkBudget work(credits);
        const std::array<double, 1> groundTime{1}, airTime{2};
        const std::array<double, 2> transferTime{2, 4};
        const std::array<MovementCatalogueInput, 3> entries{
            {{"surface",
              groundModel,
              *declaredModel(EndpointSupport::required, 2).description(),
              {3, groundTime}},
             {"space",
              airModel,
              *declaredModel(EndpointSupport::forbidden, 2).description(),
              {program ? 5. : 12., airTime}},
             {"transfer",
              linkModel,
              *declaredModel(EndpointSupport::any, 4).description(),
              {0, transferTime}}}};
        auto catalogue = MovementCatalogueBuilder().entries(entries).build(
            {70, 1}, {8, 1024, 16, 1 << 20}, work, memory);
        require(bool(catalogue.catalogue), "native declaration catalogue");
        const std::array<std::string_view, 3> selected{"surface", "space", "transfer"};
        const std::array<MovementOverride, 1> overrides{
            {{"transfer", {}, MovementObjectiveOverride{{2, 0, 0}, {51, 9}}, {}}}};
        auto values = Fixture::configuration(searchAlgorithms::aStar).values();
        auto configuration =
            NavigationConfigurationBuilder()
                .common(values, {71, 1})
                .requestPolicy(
                    {.strategy = true, .incremental = true, .partialRoute = partialPermit})
                .movements(*catalogue.catalogue,
                           selected,
                           {72, overrideCost ? 2U : 1U},
                           overrideCost ? std::span<const MovementOverride>{overrides}
                                        : std::span<const MovementOverride>{})
                .movementRequestPolicy({true, true, true});
        const NavigationResolutionLimits limits{256, {8, 1024, 16, 1 << 20}, 8, 65536};
        if (domains) {
            auto captured = configuration.capture({256, 8, 8, 16, 16, 1 << 20}, work, memory);
            require(bool(captured.input), "native fluent routing input");
            NavigationProfileBuilder builder(
                std::move(*captured.input), {73, 1}, {73, 3}, {256, 8, 1 << 20, 8}, work, memory);
            builder.routing()
                .domains(*domains)
                .search(searchAlgorithms::aStar, values.search)
                .repair(searchAlgorithms::lpaStar, {1 << 18, 32}, {73, 2})
                .end();
            if (program) {
                SmoothingSettings smoothing{"", 64, 16, 4, 16, 1 << 20, 1 << 20};
                smoothing.maximumPasses = 2;
                const std::array weights{1., .5, 0.};
                builder.smoothing(smoothing)
                    .then(smoothingAlgorithms::greedyShortcut)
                    .then(smoothingAlgorithms::catmullRom)
                    .end()
                    .steering({3, 8, .1, 1, 4, 65536})
                    .program(*program)
                    .end()
                    .following({"", 1, 100, 4, 4, 16, 8, 128, 65536}, 65536)
                    .useSteeringProgram()
                    .weights(weights)
                    .guideRecovery(4)
                    .end()
                    .execution(values.execution)
                    .recovery({RecoveryDeviationLimits{.01, .01},
                               RecoveryContinuation::replan,
                               RecoveryContinuation::waitForObservation})
                    .end();
            }
            auto built = builder.build(limits, work, memory);
            require(built.profile && built.profile->repair
                        && built.profile->configuration.values().routingDomains == *domains
                        && built.profile->configuration.origins().routingDomains
                               == ConfigurationOrigin::profile
                        && built.profile->repair->values().routingDomains == *domains,
                    "both configurations resolve the same fluent domain policy");
            return std::move(*built.profile);
        }
        auto resolved = configuration.resolve({73, overrideCost ? 3U : 1U}, limits, work, memory);
        require(bool(resolved.configuration), "resolved native composition profile");
        auto built = NavigationProfileBuilder()
                         .configuration(*resolved.configuration)
                         .repair({std::string(searchAlgorithms::lpaStar),
                                  {1 << 18, 32},
                                  {73, overrideCost ? 4U : 2U}})
                         .build({256, {8, 1024, 16, 1 << 20}}, work, memory);
        require(bool(built.profile), "native profile owner supplies static and repair snapshots");
        if (overrideCost) {
            world->transferOverride = SourceRevision{51, 9};
            otherWorld->transferOverride = SourceRevision{51, 9};
            ++world->version.revision;
            ++otherWorld->version.revision;
        }
        return *built.profile;
    }
    std::uint64_t nextRequest{1};
    NavigationBuilder contextBuilder(const NavigationProfile& profile) {
        return NavigationBuilder()
            .configuration(profile.configuration)
            .search(std::shared_ptr<const SearchRegistry>(registry))
            .repair(std::shared_ptr<const IncrementalSearchRegistry>(repairRegistry))
            .composition(input());
    }
    NavigationBuilder builder(const NavigationProfile& profile) {
        return contextBuilder(profile).body(body, world);
    }
    NavigationBuild plan(const NavigationProfile& profile, WorkBudget& work) {
        return builder(profile).build(
            scene->floor.front(), scene->floor.back(), {74, nextRequest++}, work, memory);
    }
};
NavigationReport finish(NavigationPlan& plan) {
    NavigationReport report;
    do {
        report = plan.advance(32);
    } while (report.phase == NavigationPhase::planning);
    return report;
}
void nativeComposition() {
    NativeSetup setup;
    const auto profile = setup.profile();
    WorkBudget work(credits);
    auto plan = setup.plan(profile, work);
    require(plan.plan && finish(*plan.plan).phase == NavigationPhase::ready
                && plan.plan->prepared(),
            "native builder composes generated providers under resolved profile");
    require(plan.plan->configuration().hasMovements()
                && plan.plan->configuration().movementChoices().size() == 3,
            "composition retains resolved movement contract instead of stripping selection");
    const auto report = plan.plan->report();
    require(report.sourceComposition && report.sourceComposition->ports == 6
                && report.sourceComposition->transfers == 6 && setup.samplers->calls == 1,
            "more than two directed transfers and one body acquisition");
    constexpr std::array models{groundModel, linkModel, airModel, linkModel, groundModel};
    auto execution = plan.plan->execution({75, 1});
    require(bool(execution), "native composed admission");
    const auto observed =
        observeJourney(*setup.scene, *execution, setup.scene->floor.front(), models);
    require(observed.state == setup.scene->floor.back(),
            "native composed route reaches observed ground goal");
    const auto overridden = setup.profile(true);
    WorkBudget changed(credits);
    auto cost = setup.plan(overridden, changed);
    require(cost.plan && finish(*cost.plan).phase == NavigationPhase::ready
                && cost.plan->report().search.cost > report.search.cost,
            "resolved objective override changes actual transferred models/cost");
    bool found = false;
    for (const auto& phase : cost.plan->prepared()->phases())
        found = found || phase.candidate.modelRevision() == SourceRevision{51, 9};
    require(found, "override is used by physical sequence, not only metadata");
    const std::array<double, 1> duration{1};
    const std::array<MovementOverride, 1> generation{
        {{"surface", {}, {}, MovementGeneration{0, duration}}}};
    const MovementRequestOverrides requested{{}, generation};
    const NavigationOverrides unchanged;
    const auto limited =
        profile.request({unchanged, {80, 1}, NavigationRepairRequest{{80, 2}, {}}, &requested},
                        {256, {8, 1024, 16, 1 << 20}},
                        work,
                        setup.memory);
    require(bool(limited.profile),
            "typed generation request resolved through native profile owner");
    WorkBudget limitedWork(credits);
    auto restricted = setup.plan(*limited.profile, limitedWork);
    require(restricted.plan && finish(*restricted.plan).search.status == SearchStatus::noPath
                && !restricted.plan->prepared(),
            "request generation horizon changes actual source connectivity without adding physics");

    auto input = setup.input();
    std::array<std::string_view, 1> missing{"forbidden"};
    input.ground->movements = missing;
    const auto calls = setup.samplers->calls;
    auto refused = setup.builder(profile).composition(input).build(
        setup.scene->floor.front(), setup.scene->floor.back(), {74, 2}, work, setup.memory);
    require(!refused.plan && refused.problem.issue == NavigationIssue::invalidSettings
                && setup.samplers->calls == calls,
            "unselected role refused before host sampler");
    auto competing = setup.builder(profile).movements({}).build(
        setup.scene->floor.front(), setup.scene->floor.back(), {74, 3}, work, setup.memory);
    require(!competing.plan && competing.problem.issue == NavigationIssue::invalidSettings,
            "explicit movements cannot compete with composed profile");
    std::array<std::string_view, 2> duplicate{"surface", "surface"};
    input = setup.input();
    input.ground->movements = duplicate;
    require(
        !setup.builder(profile)
             .composition(input)
             .build(
                 setup.scene->floor.front(), setup.scene->floor.back(), {74, 4}, work, setup.memory)
             .plan,
        "duplicate role models refused");
    MovementRequestOverrides disabled{std::span<const std::string_view>{}, {}};
    auto empty = NavigationConfigurationBuilder()
                     .base(profile.configuration)
                     .movementRequest(disabled, {76, 1})
                     .resolve({73, 10}, {256, {8, 1024, 16, 1 << 20}}, work, setup.memory);
    require(empty.configuration && empty.configuration->hasMovements(), "explicit empty profile");
    require(
        !setup.builder(profile)
             .configuration(*empty.configuration)
             .build(
                 setup.scene->floor.front(), setup.scene->floor.back(), {74, 5}, work, setup.memory)
             .plan,
        "empty selection does not revive referenced role/link models");
}

void nativeDestinationFrames() {
    constexpr auto ground = NavigationSourceDomain::ground;
    constexpr auto volume = NavigationSourceDomain::volume;
    for (const auto frame : {VolumeFrame::common, VolumeFrame::cardinal, VolumeFrame::oblique}) {
        NativeSetup setup({1024, -2048, 4096}, {.frame = frame});
        const auto profile = setup.profile();
        WorkBudget work(credits);
        const std::array candidates{
            NavigationDestination{1, {ground, setup.scene->floor.front()}, true, 100},
            NavigationDestination{2, {volume, setup.ports[2].state}, true, 0},
            NavigationDestination{3, {ground, setup.scene->floor.back()}, false, 0}};
        auto ranked = [&] {
            const auto captured =
                setup.contextBuilder(profile).capture({32, 32, 32, 1 << 20}, work, setup.memory);
            require(bool(captured.context), "captured mixed destination request");
            return captured.context->agent(body)
                .usingProfile(profile)
                .in(setup.world)
                .from(ground, setup.scene->floor.front())
                .rank(candidates, {91, 1}, work, setup.memory);
        }();
        require(ranked.ranking && ranked.ranking->entries()[0].candidate.id == 2
                    && ranked.ranking->entries()[0].costs
                    && ranked.ranking->entries()[2].eligibility == DestinationEligibility::excluded,
                "ranked mixed destination survives the setup context and keeps domain IDs");
        const auto selectedCost = ranked.ranking->entries()[0].costs->route;
        auto selected = ranked.ranking->open(2, {91, 2});
        require(
            selected.plan && finish(*selected.plan).phase == NavigationPhase::ready
                && setup.scene->matchesPort(selected.plan->prepared()->request().terminal,
                                            setup.scene->airEnd)
                && selected.plan->report().search.cost == selectedCost
                && setup.samplers->calls == 1,
            "a selected cross-domain endpoint uses the same source and common-frame projection");
    }
}
void partialTargetFrames() {
    constexpr auto ground = NavigationSourceDomain::ground;
    constexpr auto volume = NavigationSourceDomain::volume;
    constexpr Vec3 origin{1024, -2048, 4096};
    for (const auto frame : {VolumeFrame::common, VolumeFrame::cardinal, VolumeFrame::oblique}) {
        NativeSetup setup(origin, {.frame = frame});
        auto profile = setup.profile(false, {}, nullptr, true);
        WorkBudget work(credits);
        const auto selected = profile.configuration.movements();
        const auto hold = std::find_if(selected.begin(), selected.end(), [&](const auto& value) {
            return value.entry->key() == "space";
        });
        require(hold != selected.end(), "the active profile owns its hold model");
        NavigationOverrides request;
        request.partialRoute = NavigationPartialSettings{
            NavigationPartialMode::missingData, hold->entry->choice().model, 2, .25};
        auto config = NavigationConfigurationBuilder()
                          .base(profile.configuration)
                          .request(request, {99, 1})
                          .resolve({99, 2}, {256, {8, 1024, 16, 1 << 20}}, work, setup.memory);
        require(config.configuration.has_value(), "authorized partial request");
        const Vec3 expected = origin + Vec3{40, 4, 4};
        const auto local =
            setup.scene->volumeRotation.unrotate(expected - setup.scene->volume->origin());
        require(setup.scene->volume->bounds().classify(local) == PointRelation::outside,
                "test goal lies outside the local Volume");
        const auto start = setup.scene->floor.front();
        auto opened = NavigationBuilder()
                          .body(body, setup.world)
                          .configuration(*config.configuration)
                          .search(setup.registry)
                          .composition(setup.input())
                          .open(agent(body).from(ground, start).goal(volume, {local, {}, {}, 0}),
                                {99, 3},
                                work,
                                setup.memory);
        require(bool(opened.plan), "open one composed graph without an unavailable Volume anchor");
        const auto report = finish(*opened.plan);
        require(
            report.partialRoute && report.partialRoute->cause == SearchStatus::missingData
                && (report.partialRoute->originalGoal.position - expected).length() < 1e-9
                && !report.partialRoute->stop.support
                && report.partialRoute->stop.velocity == Vec3{}
                && opened.plan->prepared()->request().terminal == report.partialRoute->stop
                && !opened.plan->prepared()->phases().empty(),
            "trajectory crosses a valid transfer and retains the requested target in common coordinates");
        std::optional<MovementExecution> execution;
        require(opened.plan->execution(execution, {100, 1}),
                "the prefix is transferred with its original Volume target");
        MovementObservation observed{body, setup.world->revision(), 1, 0, start, {}};
        for (unsigned tick = 0;
             tick < 256 && execution->report().phase != ExecutionPhase::completed;
             ++tick) {
            const auto proposed = execution->propose(observed, step);
            require(bool(proposed.command), "observed command for a mixed prefix");
            const auto& command = *proposed.command;
            if (command.kind() == MovementCommandKind::advance)
                integrateAdvance(*setup.world, command, observed);
            else
                observed.owner = command.execution();
            ++observed.version;
            execution->acknowledge({command.execution(),
                                    command.sequence(),
                                    ExecutionReceiptStatus::applied,
                                    {},
                                    observed});
        }
        const auto continuation = NavigationPartialContinuation::capture(*execution);
        require(continuation && continuation->originalGoal() == report.partialRoute->originalGoal
                    && !execution->arrival(),
                "only the observed mixed hold permits a continuation");
        auto anchor = observed.state;
        anchor.position =
            setup.scene->volumeRotation.unrotate(anchor.position - setup.scene->volume->origin());
        const auto resume = agent(body)
                                .resume(continuation,
                                        observed,
                                        NavigationStopConnector{hold->entry->choice().model, 2})
                                .from(volume, anchor);
        auto planner = setup.builder(profile).configuration(*config.configuration);
        WorkBudget next(credits), untouched(credits);
        auto unchanged = planner.open(resume, {99, 4}, next, setup.memory);
        require(bool(unchanged.plan),
                "opening uses the original local target and the explicit Volume anchor");
        auto edited = setup.input();
        edited.volume->translation.x += 1;
        const auto drifted =
            planner.composition(edited).open(resume, {99, 5}, untouched, setup.memory);
        require(!drifted.plan && drifted.problem.issue == NavigationIssue::stale
                    && untouched.used() == 0,
                "a changed projection cannot silently move the original goal");
    }
}

void nativeDestinationResources() {
    constexpr auto ground = NavigationSourceDomain::ground;
    NativeSetup setup;
    const auto profile = setup.profile();
    const std::array candidates{
        NavigationDestination{5, {ground, setup.scene->floor.back()}, true, 0}};
    auto request = agent(body).from(setup.scene->floor.front());
    auto builder = setup.builder(profile);
    WorkBudget exhausted(0), capped(credits), work(credits);
    const auto resident = setup.memory.live;
    require(builder.rank(request, candidates, {92, 1}, exhausted, setup.memory).problem.issue
                    == NavigationIssue::workLimit
                && setup.memory.live == resident,
            "the cumulative grant can refuse a ranking before allocating work buffers");
    auto input = setup.input();
    input.limits.maximumPorts = input.ports.size();
    const auto noPorts = setup.builder(profile).composition(input).rank(
        request, candidates, {92, 2}, capped, setup.memory);
    require(!noPorts.ranking && noPorts.problem.issue == NavigationIssue::memoryLimit
                && setup.memory.live == resident && setup.samplers->calls == 0,
            "candidate anchors share the composition port limit before provider acquisition");
    require(builder.rank(AgentPlanRequest(request).goal(setup.scene->floor.back()),
                         candidates,
                         {92, 3},
                         work,
                         setup.memory)
                    .problem.issue
                == NavigationIssue::invalidInput,
            "a ranking cannot silently override a point-to-point goal");
    auto ranked = builder.rank(request, candidates, {92, 4}, work, setup.memory);
    require(ranked.ranking
                && ranked.ranking->entries()[0].eligibility == DestinationEligibility::reachable,
            "ranking pins a reachable source on its original world");
    ++setup.world->version.revision;
    auto stale = ranked.ranking->open(5, {92, 5});
    require(!stale.plan && stale.problem.issue == NavigationIssue::stale
                && ranked.ranking->entries().size() == 1,
            "a new world epoch prevents opening a plan from stale evidence");

    auto excluded = candidates;
    excluded.front().allowed = false;
    auto spareWorld = std::make_shared<Host>(setup.world->origin, false);
    const std::weak_ptr<MovementWorld> witness = spareWorld;
    auto filtered = setup.builder(profile)
                        .body(body, std::move(spareWorld))
                        .rank(request, excluded, {92, 6}, work, setup.memory);
    require(filtered.ranking && witness.expired()
                && filtered.ranking->entries()[0].eligibility == DestinationEligibility::excluded,
            "with no selectable result, the ranking keeps only its historical rows");
}
void nativeOwnership() {
    NativeSetup setup;
    auto profile = setup.profile();
    WorkBudget work(credits);
    auto draft = setup.contextBuilder(profile);
    NavigationContextBuild captured;
    {
        std::string surface = "surface", space = "space", transfer = "transfer";
        std::array<std::string_view, 1> a{surface}, b{space};
        auto ports = setup.ports;
        auto transfers = setup.transfers;
        for (auto& value : transfers)
            value.movement = transfer;
        auto input = setup.input();
        input.ground->movements = a;
        input.volume->movements = b;
        input.ports = ports;
        input.transfers = transfers;
        captured = draft.composition(input).capture({32, 32, 32, 1 << 20}, work, setup.memory);
        require(captured.context.has_value(), "composition captured with owned tables");
        surface.assign(surface.size(), 'x');
        space.assign(space.size(), 'x');
        transfer.assign(transfer.size(), 'x');
        ports.clear();
        transfers.clear();
    }
    auto first = captured.context->agent(body)
                     .usingProfile(profile)
                     .in(setup.world)
                     .from(setup.scene->floor.front())
                     .goal(setup.scene->floor.back());
    auto second = captured.context->agent({42})
                      .usingProfile(profile)
                      .in(setup.otherWorld)
                      .from(setup.scene->floor.front())
                      .goal(setup.scene->floor.back());
    profile.repair.reset(); // requests own their snapshots already.
    auto one = first.open({74, 1}, work, setup.memory);
    auto two = second.open({74, 2}, work, setup.memory);
    captured.context.reset();
    require(one.plan && two.plan && finish(*one.plan).phase == NavigationPhase::ready
                && finish(*two.plan).phase == NavigationPhase::ready && setup.samplers->calls == 2,
            "captured setup survives table owners, isolates two bodies and requests");
    const auto calls = setup.samplers->calls;
    auto refused =
        setup.builder(profile)
            .body({43}, setup.world)
            .build(
                setup.scene->floor.front(), setup.scene->floor.back(), {74, 3}, work, setup.memory);
    require(!refused.plan && refused.problem.source == SearchSourceStatus::unsupported
                && setup.samplers->calls == calls + 1,
            "body-specific acquisition refuses unknown body");
    auto input = setup.input();
    input.ground->samplers.reset();
    require(!setup.builder(profile)
                 .composition(input)
                 .capture({32, 32, 32, 1 << 20}, work, setup.memory)
                 .context,
            "missing owned provider refused during capture");
    const auto selected = profile.configuration.movements();
    const auto choice = [&](std::string_view key) {
        const auto found = std::find_if(selected.begin(), selected.end(), [&](const auto& value) {
            return value.entry->key() == key;
        });
        require(found != selected.end(), "fixture selected key");
        return found->entry->choice();
    };
    const auto a = choice("surface"), b = choice("space"), c = choice("transfer");
    auto model = std::make_shared<EpochModel>(c.model);
    const std::array<MovementCatalogueInput, 3> entries{
        {{"surface", a.model->revision(), a.model, {a.maximumDistance, a.durations}},
         {"space", b.model->revision(), b.model, {b.maximumDistance, b.durations}},
         {"transfer", model->revision(), model, {c.maximumDistance, c.durations}}}};
    auto catalogue = MovementCatalogueBuilder().entries(entries).build(
        {81, 1}, {8, 1024, 16, 1 << 20}, work, setup.memory);
    require(bool(catalogue.catalogue), "external-model catalogue created");
    const std::array<std::string_view, 3> keys{"surface", "space", "transfer"};
    auto values = profile.configuration.values();
    auto configuration = NavigationConfigurationBuilder()
                             .common(values, {82, 1})
                             .requestPolicy({})
                             .movements(*catalogue.catalogue, keys, {83, 1})
                             .movementRequestPolicy({})
                             .resolve({84, 1}, {256, {8, 1024, 16, 1 << 20}}, work, setup.memory);
    require(bool(configuration.configuration),
            "external model snapshot resolved before acquisition");
    NavigationProfile external{*configuration.configuration, {}};
    setup.samplers->callback = [&](WorkContext&) { ++model->version.revision; };
    const auto stale = setup.plan(external, work);
    require(!stale.plan && stale.problem.source == SearchSourceStatus::stale,
            "host acquisition cannot publish a model newer than the resolved profile snapshot");
}
void nativeResources() {
    NativeSetup setup;
    const auto profile = setup.profile();
    auto unresolved = setup.input();
    unresolved.ground->mesh.reset();
    unresolved.ground->samplers.reset();
    unresolved.volume->volume.reset();
    const auto residentBeforeCheck = setup.memory.live;
    WorkBudget selectionWork(credits);
    const auto checked = checkNavigationSourceSelection(
        profile.configuration, unresolved, selectionWork, setup.memory);
    require(checked.issue == NavigationIssue::none && setup.samplers->calls == 0
                && setup.memory.live == residentBeforeCheck,
            "selection preflight needs no geometry and retains no payload or sampler");
    const auto selectionCredits = selectionWork.used();
    for (bool exact : {true, false}) {
        WorkBudget granted(selectionCredits - (exact ? 0 : 1));
        const auto checkedAgain = checkNavigationSourceSelection(
            profile.configuration, unresolved, granted, setup.memory);
        require((checkedAgain.issue == NavigationIssue::none) == exact
                    && (exact || checkedAgain.issue == NavigationIssue::workLimit)
                    && setup.memory.live == residentBeforeCheck,
                "selection preflight grant exact/one short releases all scratch");
    }
    unresolved.limits.maximumScratchBytes = 0;
    WorkBudget limitedCheck(credits);
    require(checkNavigationSourceSelection(
                profile.configuration, unresolved, limitedCheck, setup.memory)
                        .issue
                    == NavigationIssue::memoryLimit
                && setup.memory.live == residentBeforeCheck,
            "selection scratch quota zero refuses before acquiring geometry");
    WorkBudget measure(credits);
    auto built = setup.plan(profile, measure);
    require(bool(built.plan), "resource baseline open");
    const auto measured = built.plan->report();
    require(measured.sourceComposition.has_value(), "native source resource report");
    const auto stats = *measured.sourceComposition;
    const auto opening = measure.used();
    built.plan.reset();
    for (bool exact : {true, false}) {
        auto input = setup.input();
        input.limits.maximumRetainedBytes = stats.peakRetainedBytes - (exact ? 0 : 1);
        WorkBudget work(credits);
        auto plan = setup.builder(profile).composition(input).build(
            setup.scene->floor.front(), setup.scene->floor.back(), {74, 1}, work, setup.memory);
        require(bool(plan.plan) == exact
                    && (exact || plan.problem.issue == NavigationIssue::memoryLimit),
                "aggregate retained cap exact/one byte short");
    }
    for (bool exact : {true, false}) {
        auto input = setup.input();
        input.limits.maximumScratchBytes = stats.peakScratchBytes - (exact ? 0 : 1);
        WorkBudget work(credits);
        auto plan = setup.builder(profile).composition(input).build(
            setup.scene->floor.front(), setup.scene->floor.back(), {74, 1}, work, setup.memory);
        require(bool(plan.plan) == exact
                    && (exact || plan.problem.issue == NavigationIssue::memoryLimit),
                "composition scratch exact/one byte short");
    }
    for (bool exact : {true, false}) {
        WorkBudget work(opening - (exact ? 0 : 1));
        auto plan = setup.plan(profile, work);
        require(bool(plan.plan) == exact && (exact || work.exhausted()),
                "full opening work exact/one credit short");
    }
    WorkBudget work(credits);
    const std::array<std::size_t NavigationSourceCompositionLimits::*, 4> fields{
        &NavigationSourceCompositionLimits::maximumPorts,
        &NavigationSourceCompositionLimits::maximumTransfers,
        &NavigationSourceCompositionLimits::maximumMovementKeys,
        &NavigationSourceCompositionLimits::maximumKeyBytes};
    std::size_t keyBytes{};
    for (auto key : setup.groundKeys)
        keyBytes += key.size();
    for (auto key : setup.volumeKeys)
        keyBytes += key.size();
    for (const auto& transfer : setup.transfers)
        keyBytes += transfer.movement.size();
    const std::array<std::size_t, 4> counts{setup.ports.size(),
                                            setup.transfers.size(),
                                            setup.groundKeys.size() + setup.volumeKeys.size()
                                                + setup.transfers.size(),
                                            keyBytes};
    for (std::size_t index = 0; index < fields.size(); ++index)
        for (bool exact : {true, false}) {
            auto input = setup.input();
            input.limits.*fields[index] = counts[index] - (exact ? 0 : 1);
            WorkBudget grant(credits);
            auto limited = setup.builder(profile).composition(input).build(
                setup.scene->floor.front(),
                setup.scene->floor.back(),
                {74, 100 + index * 2 + std::size_t(exact)},
                grant,
                setup.memory);
            require(bool(limited.plan) == exact
                        && (exact || limited.problem.issue == NavigationIssue::memoryLimit),
                    "ports/transfers/key-reference/key-byte caps exact and one short");
        }
    auto context = setup.builder(profile).capture({32, 32, 32, 1 << 20}, work, setup.memory);
    require(context.context.has_value(), "capture resource baseline");
    const auto bytes = context.statistics.peakBytes;
    context.context.reset();
    for (bool exact : {true, false}) {
        auto captured = setup.builder(profile).capture(
            {32, 32, 32, bytes - (exact ? 0 : 1)}, work, setup.memory);
        require(bool(captured.context) == exact, "captured keys/tables exact/one byte short");
    }
    auto builder = setup.builder(profile);
    const auto calls = setup.samplers->calls;
    WorkBudget zero(0);
    require(!builder.build(setup.scene->floor.front(),
                           setup.scene->floor.back(),
                           {74, 1},
                           zero,
                           setup.memory)
                    .plan
                && setup.samplers->calls == calls,
            "zero grant invokes no host sampler");
    const auto resident = setup.memory.live;
    setup.memory.refuse = true;
    const auto refused = setup.plan(profile, work);
    setup.memory.refuse = false;
    require(!refused.plan && setup.memory.live == resident,
            "upstream failure leaves no partial source");
    setup.samplers->callback = [](WorkContext&) { throw std::runtime_error("host sampler"); };
    const auto failure = setup.plan(profile, work);
    require(!failure.plan && failure.problem.issue == NavigationIssue::callbackFailure,
            "host acquisition exception transported without fallback");
    setup.samplers->callback = {};
    builder = setup.builder(profile);
    setup.samplers->callback = [&](WorkContext&) { builder.movements({}); };
    const auto recursive = builder.build(
        setup.scene->floor.front(), setup.scene->floor.back(), {74, 1}, work, setup.memory);
    require(!recursive.plan && recursive.problem.issue == NavigationIssue::invalidInput,
            "ignored builder reentry prevents source publication");
    std::printf(
        "native composition retained-peak=%zu scratch-peak=%zu source-work=%llu open-work=%llu\n",
        stats.peakRetainedBytes,
        stats.peakScratchBytes,
        static_cast<unsigned long long>(stats.work),
        static_cast<unsigned long long>(opening));
}
void nativeFrames() {
    for (const auto frame :
         {VolumeFrame::common, VolumeFrame::cardinal, VolumeFrame::yaw, VolumeFrame::oblique}) {
        NativeSetup setup({1024, -2048, 4096}, {.frame = frame});
        const auto profile = setup.profile();
        WorkBudget work(credits);
        auto both = setup.plan(profile, work);
        require(
            both.plan && finish(*both.plan).phase == NavigationPhase::ready,
            "Ground common frame and Volume local ports compose under cardinal/general rotation");
        auto input = setup.input();
        input.initialDomain = NavigationSourceDomain::volume;
        input.terminalDomain = NavigationSourceDomain::ground;
        auto mixed = setup.builder(profile).composition(input).build(
            setup.ports[1].state, setup.scene->floor.back(), {74, 2}, work, setup.memory);
        require(mixed.plan && finish(*mixed.plan).phase == NavigationPhase::ready
                    && setup.scene->matchesPort(mixed.plan->prepared()->request().initial,
                                                setup.scene->airStart),
                "Volume request endpoint is transported once before physical preparation");
        auto captured =
            setup.contextBuilder(profile).capture({32, 32, 32, 1 << 20}, work, setup.memory);
        require(bool(captured.context), "capture mixed providers once");
        auto& context = *captured.context;
        auto request = context.agent(body)
                           .usingProfile(profile)
                           .in(setup.world)
                           .from(NavigationSourceDomain::volume, setup.ports[1].state)
                           .goal(NavigationSourceDomain::ground, setup.scene->floor.back());
        auto tagged = request.open({74, 5}, work, setup.memory);
        require(tagged.plan && finish(*tagged.plan).phase == NavigationPhase::ready
                    && setup.scene->matchesPort(tagged.plan->prepared()->request().initial,
                                                setup.scene->airStart),
                "tagged request uses the captured Volume transform");
        const auto taggedStart = tagged.plan->prepared()->request().initial;
        auto reverse = context.agent(body)
                           .usingProfile(profile)
                           .in(setup.world)
                           .from(setup.scene->floor.front())
                           .goal(NavigationSourceDomain::volume, setup.ports[2].state)
                           .open({74, 6}, work, setup.memory);
        require(reverse.plan && finish(*reverse.plan).phase == NavigationPhase::ready
                    && setup.scene->matchesPort(reverse.plan->prepared()->request().terminal,
                                                setup.scene->airEnd),
                "the same context opens a second route with the opposite endpoint domains");
        request.from(setup.scene->floor.front()).goal(setup.scene->floor.back());
        auto defaults = request.open({74, 7}, work, setup.memory);
        require(defaults.plan && finish(*defaults.plan).phase == NavigationPhase::ready
                    && defaults.plan->prepared()->request().initial == setup.scene->floor.front()
                    && tagged.plan->prepared()->request().initial == taggedStart,
                "untagged setters restore defaults without changing existing plans");
        request.from(static_cast<NavigationSourceDomain>(9), setup.scene->floor.front());
        const auto spent = work.used();
        require(request.open({74, 8}, work, setup.memory).problem.issue
                        == NavigationIssue::invalidInput
                    && spent == work.used(),
                "invalid native domain refused before preparing a source");
        input.ground.reset();
        input.ports = {};
        input.transfers = {};
        input.terminalDomain = NavigationSourceDomain::volume;
        const auto calls = setup.samplers->calls;
        auto air = setup.builder(profile).composition(input).build(
            setup.ports[1].state, setup.ports[2].state, {74, 3}, work, setup.memory);
        require(air.plan && finish(*air.plan).phase == NavigationPhase::ready
                    && setup.samplers->calls == calls,
                "Volume-only composition has no fabricated Ground anchor or acquisition");
        auto single = setup.contextBuilder(profile).composition(input).capture(
            {32, 32, 32, 1 << 20}, work, setup.memory);
        require(bool(single.context), "capture Volume-only providers");
        auto unavailable = single.context->agent(body)
                               .usingProfile(profile)
                               .in(setup.world)
                               .from(NavigationSourceDomain::ground, setup.scene->floor.front())
                               .goal(setup.ports[2].state);
        const auto before = work.used();
        require(unavailable.open({74, 9}, work, setup.memory).problem.issue
                        == NavigationIssue::unsupported
                    && work.used() == before && setup.samplers->calls == calls,
                "unavailable domain refuses before provider work");
        input = setup.input();
        input.volume->maximumPositionRoundTripError = -1;
        require(!setup.builder(profile)
                     .composition(input)
                     .build(setup.scene->floor.front(),
                            setup.scene->floor.back(),
                            {74, 4},
                            work,
                            setup.memory)
                     .plan,
                "invalid frame bounds refused");
    }
}
void nativeRepair() {
    NativeSetup setup;
    const auto profile = setup.profile();
    WorkBudget planning(credits), work(credits);
    auto builder = setup.builder(profile);
    auto context = builder.capture({32, 32, 32, 1 << 20}, planning, setup.memory);
    require(bool(context.context), "captured source composition for repair");
    auto snapshot = std::make_shared<Host>(setup.world->origin, false);
    auto request = context.context->agent(body)
                       .usingProfile(profile)
                       .in(setup.world)
                       .planning(snapshot)
                       .from(setup.scene->floor.front())
                       .goal(setup.scene->floor.back());
    auto opened = request.openSession({{74, 1}, {77, 1}, {78, 1}}, planning, setup.memory);
    require(bool(opened.session), "same composed native session terminal");
    auto& session = *opened.session;
    const auto settle = [&] {
        NavigationSessionReport r;
        do {
            r = session.advance(16);
        } while (r.phase == NavigationSessionPhase::planning);
        return r;
    };
    const auto initial = settle();
    require(initial.phase == NavigationSessionPhase::ready && session.prepared(),
            "composed LPA* sequence prepared");
    constexpr SourceRevision authority{79, 1};
    require(session.admit(authority, work).status == NavigationAdmissionStatus::ready,
            "one explicit source-composed authority");
    MovementObservation observation{
        body, setup.world->revision(), 1, 0, setup.scene->floor.front(), {}};
    const auto begin = session.propose(observation, step);
    require(begin && begin->command, "composed begin proposal");
    const auto sequence = begin->command->sequence();
    require(session.acknowledge({authority, sequence, ExecutionReceiptStatus::unknown, {}, {}})
                    ->report.authority
                == ExecutionAuthority::unknown,
            "unknown receipt preserves authority fence");
    // The shutter is below all Volume states/curves and above Ground motion.
    // Only the two vertical transfer arcs at x=4 cross it. Publish BOTH endpoints
    // using actual exported port IDs; no guessed dense source/leaf enumeration.
    const auto ids = session.sourcePorts();
    require(ids.size() == setup.ports.size(), "owned declared port IDs");
    const std::array changed{ids[0], ids[1]};
    auto closed = std::make_shared<Host>(setup.world->origin, true);
    closed->version.revision = 2;
    WorkBudget producer(credits), refreshed(credits);
    auto delta = SearchChangeSetBuilder().states(changed).build(
        initial.search.graph, {77, 2}, {32, 1 << 16}, producer, setup.memory);
    require(bool(delta.changes), "complete transfer-only incidence update");
    setup.world->version = closed->version;
    setup.world->blocked = true;
    const auto update = session.update(closed, *delta.changes, {78, 2}, refreshed);
    const auto repaired = update.committed ? settle() : session.report();
    if (!update.committed || repaired.phase != NavigationSessionPhase::ready
        || closed->blockedLinks == 0 || !session.prepared())
        std::fprintf(stderr,
                     "native repair committed=%d update=%d issue=%d source=%d phase=%d search=%d "
                     "blocked=%zu work=%llu states=%zu\n",
                     update.committed,
                     int(update.search.status),
                     int(update.committed ? repaired.problem.issue : update.problem.issue),
                     int(update.committed ? repaired.problem.source : update.problem.source),
                     int(repaired.phase),
                     int(repaired.search.search.status),
                     closed->blockedLinks,
                     static_cast<unsigned long long>(refreshed.used()),
                     repaired.search.search.statistics.states);
    require(update.committed && repaired.phase == NavigationSessionPhase::ready
                && closed->blockedLinks > 0 && session.prepared(),
            "same composed source repairs around the actually blocked transfer");
    require(session.pending() && session.pending()->sequence() == sequence
                && session.admit({79, 2}, work).status
                       == NavigationAdmissionStatus::authorityUnresolved,
            "planning repair does not replace an unknown engaged execution");
    ++observation.version;
    observation.owner = authority;
    session.acknowledge({authority, sequence, ExecutionReceiptStatus::applied, {}, observation});
    session.requestInterruption();
    observation.source = setup.world->revision();
    const auto stop = session.propose(observation, step);
    require(stop && stop->command && stop->command->kind() == MovementCommandKind::interrupt,
            "same authority produces the stop");
    observation.owner.reset();
    ++observation.version;
    session.acknowledge(
        {authority, stop->command->sequence(), ExecutionReceiptStatus::applied, {}, observation});
    require(session.stopped() && !session.arrival(),
            "only applied stop releases composed authority");
}

void nativeDomains() {
    NativeSetup setup;
    const auto ground = setup.profile(false, NavigationRoutingDomains::ground);
    const auto volume = setup.profile(false, NavigationRoutingDomains::volume);
    const auto mixed = setup.profile(false, NavigationRoutingDomains::groundAndVolume);
    WorkBudget work(credits);
    auto captured = setup.contextBuilder(mixed).capture({32, 32, 32, 1 << 20}, work, setup.memory);
    require(bool(captured.context), "one captured context for three profiles");
    auto& context = *captured.context;
    auto airRequest = context.agent(body)
                          .usingProfile(volume)
                          .in(setup.world)
                          .from(NavigationSourceDomain::volume, setup.ports[1].state)
                          .goal(NavigationSourceDomain::volume, setup.ports[2].state);
    auto air = airRequest.open({74, 1}, work, setup.memory);
    require(air.plan && finish(*air.plan).phase == NavigationPhase::ready
                && air.plan->report().sourceComposition->ports == 3
                && air.plan->report().sourceComposition->transfers == 0
                && setup.samplers->calls == 0,
            "Volume projection keeps Volume anchors and never acquires Ground");
    airRequest.goal(setup.scene->floor.back());
    const auto beforeRefusal = work.used();
    require(airRequest.open({74, 2}, work, setup.memory).problem.issue
                    == NavigationIssue::unsupported
                && work.used() == beforeRefusal && setup.samplers->calls == 0,
            "profile forbids even an inherited endpoint domain before provider work");

    const NavigationProfile inconsistent{ground.configuration, mixed.repair};
    auto invalid = context.agent(body)
                       .usingProfile(inconsistent)
                       .in(setup.world)
                       .planning(std::make_shared<Host>(setup.world->origin, false))
                       .from(setup.scene->floor.front())
                       .goal(setup.scene->floor[1])
                       .openSession({{75, 1}, {76, 1}, {77, 1}}, work, setup.memory);
    require(!invalid.session && invalid.problem.issue == NavigationIssue::invalidSettings
                && work.used() == beforeRefusal && setup.samplers->calls == 0,
            "a manually assembled profile cannot bypass routing permissions through repair");

    auto floor = context.agent(body)
                     .usingProfile(ground)
                     .in(setup.world)
                     .planning(std::make_shared<Host>(setup.world->origin, false))
                     .from(setup.scene->floor.front())
                     .goal(setup.scene->floor[1])
                     .openSession({{75, 1}, {76, 1}, {77, 1}}, work, setup.memory);
    require(bool(floor.session), "Ground-only session opens on the shared context");
    auto& session = *floor.session;
    const auto settle = [&] {
        auto report = session.report();
        while (report.phase == NavigationSessionPhase::planning)
            report = session.advance(32);
        return report;
    };
    const auto report = settle();
    require(report.phase == NavigationSessionPhase::ready && report.sourceComposition->ports == 3
                && report.sourceComposition->transfers == 0 && setup.samplers->calls == 1,
            "Ground session keeps Ground anchors only");
    const std::vector<SearchState> ids(session.sourcePorts().begin(), session.sourcePorts().end());
    auto snapshot = std::make_shared<Host>(setup.world->origin, false);
    snapshot->version.revision = 2;
    WorkBudget producer(credits), refreshed(credits);
    auto delta = SearchChangeSetBuilder().states(ids).build(
        report.search.graph, {76, 2}, {32, 1 << 16}, producer, setup.memory);
    require(bool(delta.changes), "restricted source change set");
    setup.world->version = snapshot->version;
    const auto update = session.update(snapshot, *delta.changes, {77, 2}, refreshed);
    const auto repaired = update.committed ? settle() : session.report();
    if (!update.committed || repaired.phase != NavigationSessionPhase::ready)
        std::fprintf(stderr,
                     "restricted update=%d issue=%d source=%d phase=%d search=%d\n",
                     int(update.search.status),
                     int(update.problem.issue),
                     int(update.problem.source),
                     int(repaired.phase),
                     int(repaired.search.search.status));
    require(update.committed && repaired.phase == NavigationSessionPhase::ready
                && std::ranges::equal(ids, session.sourcePorts()),
            "restricted source repairs without changing its active port IDs");

    auto both = setup.plan(mixed, work);
    require(both.plan && finish(*both.plan).phase == NavigationPhase::ready
                && both.plan->report().sourceComposition->ports == setup.ports.size()
                && both.plan->report().sourceComposition->transfers == setup.transfers.size(),
            "explicit mixed profile retains the full connectivity");
    auto inactive = setup.input();
    const std::array<std::string_view, 1> unknown{"host.inactive"};
    inactive.volume->movements = unknown;
    require(checkNavigationSourceSelection(ground.configuration, inactive, work, setup.memory).issue
                    == NavigationIssue::none
                && checkNavigationSourceSelection(mixed.configuration, inactive, work, setup.memory)
                           .issue
                       == NavigationIssue::invalidSettings,
            "preflight resolves only active role keys");
}

SteeringProgram chainProgram(const SteeringRegistry& registry,
                             WorkBudget& setup,
                             std::pmr::memory_resource& memory) {
    auto guards = SteeringGuardBuilder({1, 3, 2, 4096}, setup, memory)
                      .all()
                      .test({SteeringSupportCondition::present, {}})
                      .test({SteeringSupportCondition::any, .5})
                      .end()
                      .build();
    auto seek = SteeringRecipeBuilder({128, 4096}, setup, memory)
                    .linear(steeringAlgorithms::seek)
                    .build(registry);
    auto arrive = SteeringRecipeBuilder({128, 4096}, setup, memory)
                      .linear(steeringAlgorithms::arrive)
                      .build(registry);
    require(guards.guards && seek.recipe && arrive.recipe, "bounded conditional recipes");
    auto built = SteeringProgramBuilder(*guards.guards, {2, 4096}, setup, memory)
                     .when(*seek.recipe)
                     .otherwise(*arrive.recipe)
                     .build();
    require(bool(built.program), "conditional profile program");
    return std::move(*built.program);
}

std::vector<std::size_t> transferBoundaries(const MovementSequence& guide) {
    std::vector<std::size_t> fixed;
    const auto phases = guide.phases();
    for (std::size_t i = 1; i < phases.size(); ++i)
        if (phases[i - 1].candidate.modelRevision() == linkModel
            || phases[i].candidate.modelRevision() == linkModel)
            fixed.push_back(i);
    return fixed;
}

void driveChain(NavigationSession& session,
                const Host& host,
                MovementState start,
                MovementState goal,
                SourceRevision authority,
                bool disturb) {
    MovementObservation observed{body, host.revision(), 1, 0, start, {}};
    for (unsigned tick = 0; tick < 256 && !session.arrival(); ++tick) {
        const auto proposed = session.propose(observed, step);
        require(proposed && proposed->command && proposed->command->execution() == authority,
                "one followed authority issues every command");
        const auto& command = *proposed->command;
        if (command.kind() == MovementCommandKind::advance) {
            integrateAdvance(host, command, observed);
        } else {
            require((command.kind() == MovementCommandKind::begin
                     || command.kind() == MovementCommandKind::transition)
                        && observed.state == command.candidate().request().initial,
                    "observed junction is the next phase origin");
            observed.owner = authority;
        }
        ++observed.version;
        session.acknowledge(
            {authority, command.sequence(), ExecutionReceiptStatus::applied, {}, observed});
        if (disturb && command.kind() == MovementCommandKind::advance && !command.phaseFinal()
            && observed.state.velocity != Vec3{}) {
            observed.state.velocity = observed.state.velocity + Vec3{0, 0, .05};
            ++observed.version;
            const auto decision = session.propose(observed, step);
            require(decision && !decision->command && decision->update.report.recovery
                        && decision->update.report.recovery->action
                               == RecoveryAction::stopThenReplan
                        && !decision->update.report.recovery->stopObserved,
                    "observed deviation triggers configured recovery under the existing owner");
            const auto stop = session.propose(observed, step);
            require(stop && stop->command && stop->command->kind() == MovementCommandKind::interrupt
                        && stop->command->execution() == authority,
                    "the same owner requests braking");
            // Uniform deceleration over two host ticks. Observe the endpoint
            // of the brake, with support checked from the physical position.
            observed.state.position = observed.state.position + observed.state.velocity * step;
            observed.state.velocity = {};
            observed.state.support = host.support(observed.state.position);
            observed.time += 2 * step;
            observed.owner.reset();
            ++observed.version;
            const auto receipt = session.acknowledge({authority,
                                                      stop->command->sequence(),
                                                      ExecutionReceiptStatus::applied,
                                                      {},
                                                      observed});
            require(receipt && receipt->report.phase == ExecutionPhase::interrupted
                        && receipt->report.recovery && receipt->report.recovery->stopObserved
                        && session.stopped() && !session.arrival(),
                    "only the observed brake settles recovery");
            return;
        }
    }
    const auto arrival = session.arrival();
    require(!disturb && arrival && !arrival->owner && arrival->state == goal,
            "the smoothed and followed mixed route arrives by applied receipts");
}

void nativeChain() {
    for (const bool disturb : {false, true}) {
        NativeSetup setup;
        WorkBudget setupWork(credits), planning(credits), smoothing(credits), execution(credits),
            refreshed(credits);
        auto steering = std::make_shared<SteeringRegistry>();
        const auto profile = [&] {
            const auto program = chainProgram(*steering, setupWork, setup.memory);
            return setup.profile(false, NavigationRoutingDomains::groundAndVolume, &program);
        }();
        const auto start = setup.scene->floor.front(), goal = setup.scene->floor.back();
        const std::array<SteeringComposition, 2> intents{
            SteeringComposition{.target = {{3, half, start.position.z}}},
            SteeringComposition{.target = {{7, 4, 4}}}};
        auto preference = NavigationBuilder().configuration(profile.configuration);
        const auto supported = preference.composeSteering(
            *steering, SteeringProgramInput{intents}, start, step, setupWork, setup.memory);
        const auto free = preference.composeSteering(*steering,
                                                     SteeringProgramInput{intents},
                                                     setup.scene->airStart,
                                                     step,
                                                     setupWork,
                                                     setup.memory);
        require(supported.status == SteeringStatus::ready && supported.branch == 0
                    && free.status == SteeringStatus::ready && free.branch == 1,
                "the retained profile program selects from two actual observed states");

        auto captured =
            setup.contextBuilder(profile).capture({32, 32, 32, 1 << 20}, setupWork, setup.memory);
        require(bool(captured.context), "captured mixed context");
        auto opened = captured.context->agent(body)
                          .usingProfile(profile)
                          .in(setup.world)
                          .planning(std::make_shared<Host>(setup.world->origin, false))
                          .from(NavigationSourceDomain::ground, start)
                          .goal(NavigationSourceDomain::ground, goal)
                          .openSession({{74, 1}, {77, 1}, {78, 1}}, planning, setup.memory);
        require(bool(opened.session), "fluent mixed session");
        auto& session = *opened.session;
        const auto settle = [&] {
            auto report = session.report();
            for (unsigned slice = 0;
                 slice < 256 && report.phase == NavigationSessionPhase::planning;
                 ++slice)
                report = session.advance(32);
            require(report.phase == NavigationSessionPhase::ready && session.prepared(),
                    "ready mixed guide");
            return report;
        };
        const auto initial = settle();
        require(!session.admit({81, 1}, execution).committed && session.prepared(),
                "raw admission cannot bypass the selected following program");
        if (!disturb) {
            auto snapshot = std::make_shared<Host>(setup.world->origin, true);
            snapshot->version.revision = 2;
            auto delta =
                SearchChangeSetBuilder()
                    .states(session.sourcePorts())
                    .build(initial.search.graph, {77, 2}, {32, 65536}, setupWork, setup.memory);
            require(bool(delta.changes), "change set from declared mixed ports");
            setup.world->version = snapshot->version;
            setup.world->blocked = true;
            require(session.update(snapshot, *delta.changes, {78, 2}, refreshed).committed
                        && settle().source == initial.source && snapshot->blockedLinks > 0,
                    "the followed session repairs around the closed transfer");
        }
        const auto* guide = session.prepared();
        const auto original = guide->revision();
        const auto fixed = transferBoundaries(*guide);
        const auto& movement = profile.configuration.movements();
        const auto air = std::ranges::find(movement,
                                           std::string_view("space"),
                                           [](const auto& item) { return item.entry->key(); });
        require(air != movement.end() && fixed.size() >= 2,
                "air permission and protected transfers");
        const std::array editable{air->entry->choice().model};
        const SmoothingPermissions permission{{79, 1}, editable, fixed, original, true};
        SmoothingRegistry passes;
        WorkBudget empty(0);
        auto denied = session.smooth(passes, permission, {80, 1}, empty);
        require(!denied.committed && session.prepared()->revision() == original,
                "smoothing quota refusal preserves the old guide");
        auto smoothed = session.smooth(passes, permission, {80, 1}, smoothing);
        require(smoothed.committed && smoothed.report.statistics.completedPasses == 2,
                "both configured smoothing passes publish the mixed guide");
        constexpr SourceRevision authority{81, 1};
        const NavigationFollowingInput stale{
            steering, {{82, 1}, original, editable, fixed}, {83, 1}};
        const auto staleAdmission = session.follow(authority, stale, execution);
        require(!staleAdmission.committed && staleAdmission.problem.issue == NavigationIssue::stale,
                "old guide permission is stale");
        guide = session.prepared();
        const auto fences = transferBoundaries(*guide);
        const NavigationFollowingInput following{
            steering, {{82, 2}, guide->revision(), editable, fences}, {83, 1}};
        const auto admitted = session.follow(authority, following, execution);
        require(admitted.committed && admitted.following
                    && admitted.following->input == smoothed.report.output,
                "the newly published guide owns the followed motion");
        driveChain(session, *setup.world, start, goal, authority, disturb);
    }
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
            regional(VolumeFrame::yaw);
            regional(VolumeFrame::oblique);
        } else if (category == "regional-relay") {
            regionalRelay(false);
        } else if (category == "regional-revoked") {
            regionalRelay(true);
        } else if (category == "regional-streamed") {
            regionalRelay(false, true);
            regionalRelay(true, true);
        } else if (category == "regional-streamed-profile") {
            regionalStreamedProfile();
        } else if (category == "frame") {
            Fixture fixture({1024, -2048, 4096});
            journey(fixture, searchAlgorithms::dijkstra);
        } else if (category == "rotated") {
            constexpr Vec3 origin{1024, -2048, 4096};
            Fixture fixture(origin, {.frame = VolumeFrame::cardinal});
            journey(fixture, searchAlgorithms::aStar);
            Fixture blocked(origin, {.blocked = true, .frame = VolumeFrame::cardinal});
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
        } else if (category == "native-composition")
            nativeComposition();
        else if (category == "native-ownership")
            nativeOwnership();
        else if (category == "native-resources")
            nativeResources();
        else if (category == "native-frames")
            nativeFrames();
        else if (category == "native-repair")
            nativeRepair();
        else if (category == "native-domains")
            nativeDomains();
        else if (category == "native-chain")
            nativeChain();
        else if (category == "rank-frames")
            nativeDestinationFrames();
        else if (category == "partial-frames")
            partialTargetFrames();
        else if (category == "rank-resources")
            nativeDestinationResources();
        else {
            return 2;
        }
        std::printf("PASS joined movement %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Joined movement: %s\n", error.what());
        return 1;
    }
}
