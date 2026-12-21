// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/robot.h>
#include <rgn/mission/robot_regional.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/joined_movement.h>
#include <rgn/planning/regional_geometry_provider.h>
#include <rgn/planning/regional_movement.h>
#include <rgn/planning/volume_movement.h>
#include "geometry_executor.h"
#include "tracking_resource.h"
#include "volume_scene.h"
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

namespace rgn_tests::mixed {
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

inline void require(bool valid, const char* message) {
    if (!valid)
        throw std::runtime_error(message);
}

struct Host final : GroundStateSampler, MovementWorld {
    Vec3 origin;
    static constexpr SourceRevision initialRevision{53, 1};
    SourceRevision version{initialRevision};
    bool blocked;
    std::size_t blockedLinks{};
    std::size_t landingChecks{};
    MovementCoverage landingCoverage{MovementCoverage::wholeMovement};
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
        if (!request.initial.support && request.terminal.support == right) {
            ++landingChecks;
            return {MovementStatus::ready, MovementRefusal::none, landingCoverage, version};
        }
        return answer(MovementStatus::ready);
    }
};

inline MovementBuilder declaredModel(EndpointSupport support, double maximumDuration) {
    return MovementBuilder()
        .kinematics({24, 64, 16, maximumDuration}, MovementMetric::spatial)
        .objective({1, 0, 0})
        .contacts(support == EndpointSupport::required ? MovementContact::continuousSupport
                                                       : MovementContact::endpointSupport,
                  support)
        .velocityTransfer(std::nullopt)
        .controlAcceleration(72);
}
inline std::shared_ptr<const MovementModel>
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

inline GroundBuildResult buildSceneGround(Vec3 origin,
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

inline void
integrateAdvance(const Host& host, const MovementCommand& command, MovementObservation& observed) {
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
} // namespace rgn_tests::mixed
