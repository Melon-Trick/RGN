// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "journey.h"
#include "frame_clock.h"
#include "simulation/movement_descriptions.h"
#include <rgn/planning/joined_movement.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace rgn::studio {
namespace {
constexpr std::array modelKeys{simulation::demonstration::keys::walk,
                               simulation::demonstration::keys::jump,
                               simulation::demonstration::keys::dash,
                               simulation::demonstration::keys::flight,
                               simulation::demonstration::keys::transfer};
std::span<const std::string_view> selectedModels(const JourneySettings& settings) noexcept {
    constexpr static std::array mixed{modelKeys[0], modelKeys[3], modelKeys[4]};
    if (settings.mixed)
        return mixed;
    return settings.volume ? std::span(modelKeys).subspan(3, 1) : std::span(modelKeys).first(3);
}
bool validModels(const JourneySettings& settings, std::span<const std::string> models) noexcept {
    if (models.size() > modelKeys.size())
        return false;
    const auto selected = selectedModels(settings);
    // K permission keys, M host declarations: O(K*M+K^2) bounded comparisons,
    // O(1) temporary storage, no model construction or string/vector copy. The
    // finite demo keys bound admitted key bytes too; caller storage is separate.
    for (std::size_t i = 0; i < models.size(); ++i) {
        if (std::find(selected.begin(), selected.end(), models[i]) == selected.end())
            return false;
        for (std::size_t j = 0; j < i; ++j)
            if (models[i] == models[j])
                return false;
    }
    return true;
}
bool validStages(const JourneySettings& settings) noexcept {
    const auto& smoothing = settings.smoothing;
    const auto& following = settings.following;
    if (const auto& yaw = settings.orientation) {
        if (!yaw->model || yaw->key.empty()
            || yaw->key.size() > settings.profile.catalogue.maximumKeyBytes || settings.mixed
            || smoothing.enabled || following.enabled || settings.resumeAfterDeviation
            || settings.rerouteAfterExternalRefusal
            || yaw->groundVariants.size() > settings.sourceLimits.maximumStates
            || yaw->groundVariants.size()
                   > settings.sourceLimits.maximumBytes / sizeof(std::uint64_t)
            || yaw->groundVariants.empty() != settings.volume.has_value())
            return false;
    }
    if (settings.mixed
        && (!settings.volume || smoothing.enabled || following.enabled
            || settings.resumeAfterDeviation))
        return false;
    if (settings.gaze && !settings.gaze->valid())
        return false;
    const std::array ranges{settings.walk.limits.maximumRange,
                            settings.jump.limits.maximumRange,
                            settings.dash.limits.maximumRange};
    const auto validGeneration = [](std::optional<double> cap, double range) {
        return !cap || (std::isfinite(*cap) && *cap >= 0 && *cap <= range);
    };
    for (std::size_t i = 0; i < ranges.size(); ++i)
        if (!validGeneration(settings.generationDistances[i], ranges[i]))
            return false;
    if (settings.volume
        && !validGeneration(settings.volume->generationDistance,
                            settings.volume->movement.limits.maximumRange))
        return false;
    // Bound payload before any draft copy. N configured weights: O(1) metadata
    // here, O(N) value validation/owned copy in the existing quota/work resolver.
    // Demo model key checks are bounded by its finite catalogue, not a kernel cap.
    return validSmoothingSettings(smoothing.settings)
           && smoothingKeysFit(smoothing.settings, settings.maximumStrategyKeyLength)
           && smoothing.models.size() <= smoothing.settings.maximumModels
           && validModels(settings, smoothing.models)
           && validPathFollowingSettings(following.settings)
           && validSteeringSettings(following.steering)
           && following.settings.strategy.size() <= settings.maximumStrategyKeyLength
           && following.settings.strategy.size() <= following.settings.maximumKeyBytes
           && following.models.size() <= following.settings.maximumModels
           && validModels(settings, following.models)
           && following.weights.size() <= following.settings.maximumCandidates
           && following.weights.size() <= settings.profile.maximumFollowingCandidates
           && following.weights.size() <= settings.profile.maximumFollowingBytes / sizeof(double);
}
bool validPose(std::uint64_t token, const simulation::YawActuatorSettings& settings) noexcept {
    const auto parameter = std::bit_cast<double>(token);
    return simulation::YawRange::fromCayley(parameter, parameter, settings.chart).has_value();
}
MovementState
supported(const simulation::SceneWorld& world, Vec3 position, std::uint64_t pose = 0) {
    const auto support = world.contact(position, {});
    if (!support && !world.platforms.empty())
        throw std::invalid_argument("Position outside supported development surfaces");
    return {position, {}, support, pose};
}
bool sameObservation(const MovementObservation& a, const MovementObservation& b) noexcept {
    return a.owner == b.owner && a.body.value == b.body.value && a.source == b.source
           && a.state == b.state && a.version == b.version && a.time == b.time;
}
bool sameStop(const MovementObservation& a, const MovementObservation& b) noexcept {
    return !a.owner && sameObservation(a, b);
}
}
simulation::SceneWorld makeSceneWorld(const PreviewScene& scene,
                                      const JourneySettings& settings,
                                      MovementBody body,
                                      bool borrowSceneObstacles) {
    const auto& d = scene.definition();
    const auto free = d.domain == SceneDomain::volume;
    const auto mixed = d.domain == SceneDomain::mixed;
    const auto constraint = mixed  ? simulation::ForceConstraint::mixedContacts
                            : free ? simulation::ForceConstraint::freeSpace
                                   : simulation::ForceConstraint::support;
    if (bool(settings.volume) != (free || mixed) || bool(settings.mixed) != mixed
        || settings.physics.constraint != constraint)
        throw std::invalid_argument("Scene/profile actuator domain mismatch");
    const auto bottom = d.body.bottomOffset();
    const auto plane = free ? std::numeric_limits<double>::quiet_NaN()
                            : d.platforms.front().maximum().y + d.origin.y + bottom;
    if (!free && !std::isfinite(plane))
        throw std::invalid_argument("Development contact plane range");
    simulation::BoxBodyWorld box(body,
                                 scene.revision(),
                                 settings.gravity,
                                 d.body,
                                 !free,
                                 plane,
                                 settings.maximumSubdivision);
    std::vector<simulation::Platform> surfaces;
    surfaces.reserve(d.platforms.size());
    for (const auto& p : d.platforms) {
        if (p.maximum().y + d.origin.y + bottom != plane)
            throw std::invalid_argument("Development host requires coplanar horizontal platforms");
        surfaces.push_back({p.minimum().x + d.origin.x,
                            p.maximum().x + d.origin.x,
                            p.minimum().z + d.origin.z,
                            p.maximum().z + d.origin.z});
    }
    const auto physicalOrigin = free ? Vec3{} : d.origin;
    if (borrowSceneObstacles && physicalOrigin == Vec3{})
        box.sceneObstacles = d.obstacles;
    else
        for (const auto& obstacle : d.obstacles) {
            const auto bounds = Aabb::fromCorners(obstacle.minimum() + physicalOrigin,
                                                  obstacle.maximum() + physicalOrigin);
            if (!bounds)
                throw std::invalid_argument("Development obstacle range");
            box.obstacles.push_back(*bounds);
        }
    simulation::SceneWorld result{std::move(box), std::move(surfaces)};
    if (const auto& yaw = settings.orientation) {
        if (!yaw->model)
            throw std::invalid_argument("Missing oriented movement model");
        result.physics.yaw = simulation::YawActuatorProfile{yaw->model->revision(), yaw->actuator};
        // Keep the sampler's own revision-stable V tokens. One O(V) bounded
        // setup copy, with no per-plan or per-sample copy of the table.
        result.groundPoses = yaw->groundVariants;
    }
    if (free || mixed) {
        result.domain = Aabb::fromCorners(d.localBounds.minimum() + physicalOrigin,
                                          d.localBounds.maximum() + physicalOrigin);
        if (!result.domain)
            throw std::invalid_argument("Physical Volume domain range");
    }
    if (mixed)
        result.mixedContactTolerance = settings.physics.contactPositionTolerance;
    return result;
}
NavigationConfiguration SceneJourney::profile(const JourneySettings& settings,
                                              SourceRevision revision,
                                              std::pmr::memory_resource& memory,
                                              std::string_view movement) {
    const auto nonnegative = [](double value) { return std::isfinite(value) && value >= 0; };
    const auto positive = [&](double value) { return nonnegative(value) && value > 0; };
    const auto holdingForce = settings.gravity * (-settings.physics.mass);
    if (!validStages(settings) || !std::isfinite(settings.physicalStep)
        || settings.physicalStep <= 0 || !std::isfinite(settings.playbackRate)
        || settings.playbackRate <= 0 || !settings.maximumStepsPerFrame
        || !settings.searchExpansionsPerTick || !settings.previewSamplesPerAction
        || !settings.gravity.finite()
        || ((!settings.volume || settings.mixed)
            && (settings.gravity.x != 0 || settings.gravity.z != 0 || settings.gravity.y >= 0))
        || ((!settings.volume || settings.mixed)
            && (!positive(settings.generation.edgeSpacing)
                || !nonnegative(settings.generation.maximumProjectionDistance)))
        || !nonnegative(settings.checks.positionTolerance)
        || !nonnegative(settings.checks.velocityTolerance)
        || !nonnegative(settings.execution.positionTolerance)
        || !nonnegative(settings.execution.velocityTolerance)
        || !nonnegative(settings.execution.timeTolerance)
        || !positive(settings.execution.maximumStep)
        || settings.physicalStep > settings.execution.maximumStep || !settings.physics.valid()
        || (settings.volume
            && (!holdingForce.finite() || holdingForce.length() > settings.physics.maximumForce)))
        throw std::invalid_argument("Invalid journey settings");
    WorkBudget work(settings.profile.work);
    if (settings.volume) {
        if ((!settings.orientation && !positive(settings.volume->duration))
            || settings.volume->variants.empty()
            || settings.volume->variants.size()
                   > settings.volume->source.maximumRetainedBytes / sizeof(VolumeMovementVariant))
            throw std::invalid_argument("Invalid Volume variants/duration");
        if (settings.orientation && !work.consume(settings.volume->variants.size()))
            throw std::invalid_argument("Oriented Volume profile work limit");
        for (const auto& variant : settings.volume->variants)
            if (settings.orientation
                    ? variant.velocity != Vec3{}
                          || !validPose(variant.hostState, settings.orientation->actuator)
                    : !variant.velocity.finite() || variant.hostState != 0)
                throw std::invalid_argument("Unsupported physical Volume variant");
    }
    if (!settings.orientation && (!settings.volume || settings.mixed))
        for (const auto duration : settings.durations)
            if (!positive(duration))
                throw std::invalid_argument("Invalid movement duration");
    std::array<MovementCatalogueInput, modelKeys.size()> declarations{};
    std::size_t count{};
    if (const auto& yaw = settings.orientation) {
        if (!movement.empty() || !positive(yaw->duration) || !nonnegative(yaw->maximumDistance)
            || !nonnegative(yaw->actuator.maximumSpeed)
            || !nonnegative(yaw->actuator.maximumAcceleration) || !work.consume(2)
            || !work.consume(yaw->groundVariants.size()) || !validPose(yaw->spawn, yaw->actuator)
            || !validPose(yaw->goal, yaw->actuator)
            || !std::ranges::all_of(yaw->groundVariants,
                                    [&](auto pose) { return validPose(pose, yaw->actuator); }))
            throw std::invalid_argument("Invalid oriented movement profile");
        declarations[count++] = {
            yaw->key,
            yaw->model->revision(),
            yaw->model,
            {yaw->maximumDistance, std::span<const double>(&yaw->duration, 1)}};
        movement = yaw->key;
    } else {
        const std::array descriptions{settings.walk, settings.jump, settings.dash};
        for (std::size_t i = 0; i < descriptions.size(); ++i)
            declarations[count++] = {
                modelKeys[i],
                {10 + i, revision.revision},
                descriptions[i],
                {settings.generationDistances[i].value_or(descriptions[i].limits.maximumRange),
                 std::span<const double>(&settings.durations[i], 1)}};
    }
    if (settings.volume && !settings.orientation) {
        const auto& volume = *settings.volume;
        declarations[count++] = {
            modelKeys[3],
            {13, revision.revision},
            volume.movement,
            {volume.generationDistance.value_or(volume.movement.limits.maximumRange),
             std::span<const double>(&volume.duration, 1)}};
    }
    if (settings.mixed) {
        const auto& mixed = *settings.mixed;
        if (!positive(mixed.duration))
            throw std::invalid_argument("Invalid mixed transfer duration");
        for (const auto& port : mixed.ports)
            if (!port.supported.finite() || !port.airborne.finite()
                || !port.departureVelocity.finite())
                throw std::invalid_argument("Invalid mixed navigation port");
        declarations[count++] = {
            modelKeys[4],
            {14, revision.revision},
            mixed.transfer,
            {mixed.transfer.limits.maximumRange, std::span<const double>(&mixed.duration, 1)}};
    }
    auto available = MovementCatalogueBuilder()
                         .entries(std::span(declarations).first(count))
                         .build(revision, settings.profile.catalogue, work, memory);
    if (available.status == MovementCatalogueStatus::allocationFailure)
        throw std::bad_alloc();
    if (!available.catalogue)
        throw std::invalid_argument("Development movement catalogue refused");
    const auto selected = movement.empty() ? selectedModels(settings)
                                           : std::span<const std::string_view>{&movement, 1};
    NavigationSettings values{settings.strategy,
                              settings.searchLimits,
                              settings.checks,
                              settings.sequenceLimits,
                              settings.execution,
                              settings.maximumPathBytes};
    if (settings.smoothing.enabled)
        values.smoothing = settings.smoothing.settings;
    if (settings.following.enabled) {
        values.steering = settings.following.steering;
        values.following = NavigationFollowingSettings{settings.following.settings,
                                                       settings.following.weights,
                                                       settings.following.maximumPolicyBytes};
    }
    auto resolved = NavigationConfigurationBuilder()
                        .common(values, revision)
                        .requestPolicy({})
                        .movements(*available.catalogue, selected, revision)
                        .movementRequestPolicy({})
                        .resolve(revision,
                                 {settings.maximumStrategyKeyLength,
                                  settings.profile.resolution,
                                  settings.profile.maximumFollowingCandidates,
                                  settings.profile.maximumFollowingBytes},
                                 work,
                                 memory);
    if (resolved.status == ConfigurationStatus::allocationFailure
        || resolved.movementIssue == MovementCatalogueStatus::allocationFailure)
        throw std::bad_alloc();
    if (!resolved.configuration)
        throw std::invalid_argument("Invalid navigation configuration");
    return std::move(*resolved.configuration);
}
// Move the by-value settings into their owner: O(1) standard container moves,
// instead of another O(V+K) payload copy for V variants/K strategy characters.
// Caller argument construction and profile/geometry construction are separate.
SceneJourney::SceneJourney(PreviewScene& scene,
                           SceneBuilders builders,
                           JourneySettings settings,
                           MovementBody body,
                           std::pmr::memory_resource& memory,
                           std::optional<simulation::LinearNeighborSettings> neighbor)
    : scene_(scene), builders_(builders), settings_(std::move(settings)), body_(body),
      memory_(memory), configured_(profile(settings_, scene.revision(), memory)),
      steering_(settings_.following.enabled ? std::make_shared<SteeringRegistry>() : nullptr),
      world_(makeSceneWorld(scene, settings_, body)),
      neighbor_(neighbor ? std::optional<simulation::LinearNeighbor>(
                               std::in_place, world_.physics.shape, std::move(*neighbor))
                         : std::nullopt),
      host_(world_,
            world_,
            body,
            supported(world_,
                      scene.definition().spawn
                          + (scene.definition().domain == SceneDomain::volume
                                 ? Vec3{}
                                 : scene.definition().origin),
                      settings_.orientation ? settings_.orientation->spawn : 0),
            settings_.physics,
            nullptr,
            nullptr,
            neighbor_ ? &*neighbor_ : nullptr),
      gaze_(memory) {
    if (neighbor_
        && (!settings_.volume || settings_.mixed || settings_.orientation
            || settings_.following.enabled || settings_.resumeAfterDeviation
            || (settings_.rerouteAfterExternalRefusal && settings_.smoothing.enabled)))
        throw std::invalid_argument(
            "External neighbor requires a Volume profile with rest endpoints");
    refreshNeighbor();
}

void SceneJourney::refreshNeighbor() noexcept {
    if (!neighbor_)
        return;
    const auto time = host_.snapshot().time;
    if (neighbor_->observationsAvailable(time) && neighbor_->boundsRevision())
        lastNeighbor_ = neighbor_->observe(time);
}

JourneyView SceneJourney::view() const noexcept {
    auto observation = host_.snapshot();
    const auto origin = displayOrigin();
    observation.state.position = observation.state.position + origin;
    auto external = lastNeighbor_;
    if (external)
        external->state.position = external->state.position + origin;
    std::optional<GazeCue> cue;
    if (settings_.gaze && execution_
        && ((phase_ == JourneyPhase::ready && !observation.owner)
            || (phase_ == JourneyPhase::executing
                && observation.owner == SourceRevision{attempt_, 1}))) {
        cue = gaze_.select(observation.source, execution_->report().elapsed, *settings_.gaze);
        if (cue)
            cue->point = cue->point + origin;
    }
    const auto* yaw = world_.yawActuator();
    const auto heading =
        yaw ? simulation::YawRange::displayHeading(
                  std::bit_cast<double>(observation.state.hostState), yaw->settings.chart)
            : std::nullopt;
    return {observation,
            prediction_,
            external,
            {},
            neighbor_ ? neighbor_->parts() : std::span<const Aabb>{},
            {},
            cue,
            gazeUnavailable_,
            {},
            heading};
}
namespace {
// One exact world state alongside the supported graph. Native IDs and edges
// are unchanged. Only JoinedMovementSource supplies its declared outgoing
// links. The join owns the attempt revision, and the child guards staleness.
class ObservedStart final : public MovementSource {
public:
    ObservedStart(GroundMovementSource& ground, MovementState observed) noexcept
        : ground_(ground), observed_(observed), id_{ground.states().size()} {}
    SearchState id() const noexcept {
        return id_;
    }
    SourceRevision revision() const noexcept override {
        return ground_.revision();
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        return ground_.exhaustionStatus();
    }
    MovementNodeResult state(SearchState state, WorkContext& context) override {
        if (state != id_)
            return ground_.state(state, context);
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        return {SearchSourceStatus::ready, observed_};
    }
    SearchSourceStatus
    expand(SearchState state, MovementTransitionSink& sink, WorkContext& context) override {
        if (state != id_)
            return ground_.expand(state, sink, context);
        return context.work.consume(1) ? SearchSourceStatus::ready : SearchSourceStatus::workLimit;
    }
    MovementLookup describe(SearchAction action, WorkContext& context) override {
        return ground_.describe(action, context);
    }

private:
    GroundMovementSource& ground_;
    MovementState observed_;
    SearchState id_;
};
}
struct SceneJourney::MixedSource {
    std::unique_ptr<GroundMovementSource> ground;
    std::unique_ptr<MovementSource> volume;
    std::optional<ObservedStart> observedStart;
    std::array<MovementSourceLink, 3> links;
    std::optional<JoinedMovementSource> joined;
};
struct SceneJourney::EditCandidate {
    PreviewScene scene;
    JourneySettings settings;
    simulation::SceneWorld world;
    NavigationConfiguration profile;
    std::shared_ptr<const SteeringRegistry> steering;
};
SceneJourney::~SceneJourney() = default;
void SceneJourney::retirePlanner() noexcept {
    plan_.reset();
    mixedSource_.reset();
}
void SceneJourney::retireRoute() noexcept {
    // Destroy borrowers before their world/mesh/profile. O(S+Q+A+P) teardown
    // for states, queue, prepared phases, preview; allocator costs excluded.
    // NavigationPlan retires its own search/source on completion. No refund.
    execution_.reset();
    retirePlanner();
    prediction_.clear();
    gaze_.reset();
    gazeUnavailable_ = false;
    proposal_.reset();
    smoothing_.reset();
    following_.reset();
    policy_.reset();
    command_.reset();
}
bool SceneJourney::requestEdit(const PreviewDefinition& definition,
                               const JourneySettings& settings) {
    if (neighbor_)
        return false;
    if (queued_ != JourneyAction::none || requestedEdit_ || pendingEdit_)
        return false;
    if (!validStages(settings) || definition.domain != scene_.definition().domain
        || bool(settings.volume) != (definition.domain != SceneDomain::ground)
        || bool(settings.mixed) != (definition.domain == SceneDomain::mixed)
        || (settings.volume && definition.origin != scene_.definition().origin)
        || settings.strategy.size() > settings.maximumStrategyKeyLength
        || (settings.volume
            && settings.volume->variants.size() > settings.volume->source.maximumRetainedBytes
                                                      / sizeof(VolumeMovementVariant))) {
        editPhase_ = EditPhase::refused;
        editIssue_ = EditIssue::settings;
        return false;
    }
    // Bound the retained draft BEFORE copying external vectors. For B boxes,
    // O(B) copy/O(B) payload; later scene construction separately caps triangles,
    // Ground and retained capacities. Caller storage/allocator metadata excluded.
    if (!fitsSceneGeometry(definition)) {
        editPhase_ = EditPhase::refused;
        editIssue_ = EditIssue::geometryLimit;
        return false;
    }
    try {
        requestedEdit_.emplace(EditRequest{definition, settings});
    } catch (const std::bad_alloc&) {
        editPhase_ = EditPhase::refused;
        editIssue_ = EditIssue::allocation;
        return false;
    }
    editPhase_ = EditPhase::queued;
    editIssue_ = EditIssue::none;
    return true;
}
void SceneJourney::stageEdit() {
    auto request = std::move(*requestedEdit_);
    requestedEdit_.reset();
    const auto current = scene_.revision();
    if (current.revision == std::numeric_limits<std::uint64_t>::max()) {
        editPhase_ = EditPhase::refused;
        editIssue_ = EditIssue::revisionExhausted;
        return;
    }
    const SourceRevision revision{current.identity, current.revision + 1};
    try {
        editIssue_ = EditIssue::settings;
        auto configured = profile(request.settings, revision, memory_);
        if ((!request.settings.volume || request.settings.mixed)
            && request.definition.body.bottomOffset() != scene_.definition().body.bottomOffset()) {
            editPhase_ = EditPhase::refused;
            editIssue_ = EditIssue::bodyShape;
            return;
        }
        editIssue_ = EditIssue::buildOrDefinition;
        PreviewScene candidate(std::move(request.definition), builders_, revision, memory_);
        if (candidate.revision() != revision)
            throw std::invalid_argument("Builder returned another revision");
        editIssue_ = EditIssue::bodyState;
        auto physical = makeSceneWorld(candidate, request.settings, body_);
        if ((!request.settings.volume || request.settings.mixed)
            && physical.plane() != world_.plane())
            throw std::invalid_argument(
                "Changing the physical contact plane requires another host capability");
        const auto physicalOrigin = candidate.definition().domain == SceneDomain::volume
                                        ? Vec3{}
                                        : candidate.definition().origin;
        supported(physical, candidate.definition().spawn + physicalOrigin);
        supported(physical, candidate.definition().goal + physicalOrigin);
        auto registry = steering_;
        if (request.settings.following.enabled && !registry)
            registry = std::make_shared<SteeringRegistry>();
        else if (!request.settings.following.enabled)
            registry.reset();
        pendingEdit_ = std::make_unique<EditCandidate>(EditCandidate{std::move(candidate),
                                                                     std::move(request.settings),
                                                                     std::move(physical),
                                                                     std::move(configured),
                                                                     std::move(registry)});
    } catch (const std::bad_alloc&) {
        editPhase_ = EditPhase::refused;
        editIssue_ = EditIssue::allocation;
        return;
    } catch (const std::exception&) {
        editPhase_ = EditPhase::refused;
        return;
    }
    editPhase_ = EditPhase::waitingForStop;
    editIssue_ = EditIssue::none;
    if (host_.snapshot().owner)
        interrupt(); // OLD world, commands and physical grant.
    else
        publishEdit();
}
void SceneJourney::publishEdit() {
    if (!pendingEdit_ || host_.snapshot().owner)
        return;
    auto& candidate = *pendingEdit_;
    const auto before = host_.snapshot();
    const auto support = candidate.world.contact(before.state.position, before.state.velocity);
    const auto* oldYaw = world_.yawActuator();
    const auto* yaw = candidate.world.yawActuator();
    const bool sameChart =
        oldYaw && yaw ? oldYaw->settings.chart == yaw->settings.chart : oldYaw == yaw;
    auto issue = EditIssue::none;
    if (!host_.canPublishScene()
        || ((!candidate.settings.volume || candidate.settings.mixed) && !support) || !sameChart
        || (!yaw && before.state.hostState != 0))
        issue = EditIssue::bodyState;
    else {
        WorkBudget work(candidate.settings.physicalWork);
        WorkContext context{work, memory_};
        const auto held =
            yaw ? simulation::YawPhase::build(
                      {before.state, before.state, body_, candidate.settings.physicalStep},
                      yaw->settings)
                : simulation::YawPhaseBuild{MovementStatus::ready};
        const simulation::ForceMotion still{before.state.position, {}, {}, {}};
        simulation::ForceTrajectory pose(still, 0, 0, held.phase ? &*held.phase : nullptr);
        const auto checked = held.status == MovementStatus::ready
                                 ? candidate.world.validateActual(body_, pose, context)
                                 : candidate.world.physics.answer(held.status, held.refusal);
        if (checked.status == MovementStatus::workLimit)
            issue = EditIssue::workLimit;
        else if (checked.status == MovementStatus::refused
                 && checked.refusal == MovementRefusal::collision)
            issue = EditIssue::collision;
        else if (checked.status != MovementStatus::ready
                 || checked.coverage != MovementCoverage::wholeMovement
                 || checked.source != candidate.scene.revision())
            issue = EditIssue::bodyState;
    }
    if (issue != EditIssue::none) {
        pendingEdit_.reset();
        editPhase_ = EditPhase::refused;
        editIssue_ = issue;
        return;
    }
    // One owner-thread publication, no callbacks/allocations after admission.
    // Move payloads, never reconstruct the actuator. O(Bold+Mold) destruction,
    // O(1) moves, old borrowers retired first. Candidate build/check are separate;
    // old+candidate payload peaks are bounded by their individual public quotas.
    static_assert(std::is_nothrow_move_assignable_v<PreviewScene>);
    static_assert(std::is_nothrow_move_assignable_v<simulation::SceneWorld>);
    static_assert(std::is_nothrow_move_assignable_v<JourneySettings>);
    static_assert(std::is_nothrow_move_assignable_v<NavigationConfiguration>);
    retireRoute();
    scene_ = std::move(candidate.scene);
    world_ = std::move(candidate.world);
    modelName_ = {};
    configured_ = std::move(candidate.profile);
    steering_ = std::move(candidate.steering);
    settings_ = std::move(candidate.settings);
    host_.publishedScene(support, settings_.physics);
    pendingEdit_.reset();
    phase_ = JourneyPhase::idle;
    playing_ = false;
    simulationRunning_ = false;
    accumulated_ = 0;
    next_ = 0;
    modelName_ = {};
    problem_.clear();
    executionProblem_ = {};
    navigationReport_ = {};
    recovery_.reset();
    editPhase_ = EditPhase::published;
    editIssue_ = EditIssue::none;
}
void SceneJourney::fail(const char* message) {
    retirePlanner();
    if (recovery_ && recovery_->inspection.phase != JourneyRecoveryPhase::cancelled)
        recovery_->inspection.phase = JourneyRecoveryPhase::refused;
    problem_ = message;
    phase_ = JourneyPhase::failed;
    playing_ = false;
} // Retire planner borrowers/workspace; execution may still own real control. No credit refund or fake stop.
NavigationBuild SceneJourney::planMixed(NavigationBuilder& composer,
                                        MovementState initial,
                                        MovementState terminal,
                                        bool reverse) {
    if (!terminal.support)
        return {{NavigationIssue::unsupported}, {}};
    const auto& departure = settings_.mixed->ports[reverse ? 1 : 0];
    const auto& arrival = settings_.mixed->ports[reverse ? 0 : 1];
    const auto origin = scene_.definition().origin;
    const auto& volumeGeometry = *scene_.volume().volume;
    WorkContext context{*navigation_, memory_};
    MovementState volumeStart{departure.airborne, departure.departureVelocity, {}, 0};
    bool recovery = false;
    if (!initial.support) {
        const auto reference = Aabb::fromCorners(initial.position, initial.position);
        const auto bounds =
            reference ? simulation::outerBodyBox(*reference, world_.physics.shape.envelope())
                      : std::nullopt;
        if (!bounds)
            return {{NavigationIssue::source, SearchSourceStatus::numericRange}, {}};
        if (!world_.admits(*bounds))
            return {{NavigationIssue::source, SearchSourceStatus::missingData}, {}};
        const simulation::ForceMotion observed{initial.position, initial.velocity, {}, {}, 0};
        simulation::ForceTrajectory pose(observed, 0, 0);
        const auto admitted = world_.validateActual(body_, pose, context);
        if (admitted.status != MovementStatus::ready)
            return {{NavigationIssue::movement,
                     SearchSourceStatus::ready,
                     SearchCreationStatus::ready,
                     admitted.status,
                     admitted.refusal},
                    {}};
        if (admitted.source != scene_.revision())
            return {{NavigationIssue::stale}, {}};
        if (admitted.coverage != MovementCoverage::wholeMovement)
            return {{NavigationIssue::unsupported}, {}};
        const auto local = initial.position - volumeGeometry.origin();
        if (!local.finite())
            return {{NavigationIssue::source, SearchSourceStatus::numericRange}, {}};
        recovery = volumeGeometry.bounds().classify(local) == PointRelation::outside;
        if (!recovery) {
            if (local + volumeGeometry.origin() != initial.position)
                return {{NavigationIssue::source, SearchSourceStatus::numericRange}, {}};
            volumeStart = {local, initial.velocity, {}, initial.hostState};
        }
    }
    std::array<MovementState, 4> anchors;
    std::size_t anchorCount = 0;
    const auto add = [&](MovementState state) {
        const SearchState id{anchorCount};
        anchors[anchorCount++] = state;
        return id;
    };
    SearchState start;
    if (initial.support)
        start = add(initial);
    const auto goal = add(terminal);
    SearchState launch;
    if (initial.support)
        launch = add(supported(world_, origin + departure.supported));
    const auto landing = add(supported(world_, origin + arrival.supported));
    const auto choice = [&](std::string_view key) {
        const auto models = configured_.movements();
        const auto selected = std::ranges::find_if(
            models, [key](const auto& entry) { return entry.entry->key() == key; });
        if (selected == models.end())
            throw std::logic_error("Missing selected mixed movement");
        return selected->entry->choice();
    };
    const std::array groundChoices{choice(modelKeys[0])}, airChoices{choice(modelKeys[3])};
    const auto link = choice(modelKeys[4]);
    auto ground = buildGroundMovementSource(*scene_.ground().mesh,
                                            world_,
                                            groundChoices,
                                            body_,
                                            settings_.generation,
                                            settings_.sourceLimits,
                                            scene_.revision(),
                                            *navigation_,
                                            memory_,
                                            std::span(anchors).first(anchorCount));
    if (!ground.source)
        return {{NavigationIssue::source, ground.status}, {}};
    auto volume =
        buildVolumeMovementSource(volumeGeometry,
                                  volumeStart,
                                  {arrival.airborne, arrival.departureVelocity * -1, {}, 0},
                                  settings_.volume->variants,
                                  airChoices,
                                  body_,
                                  settings_.volume->source,
                                  scene_.revision(),
                                  *navigation_,
                                  memory_);
    if (!volume.source)
        return {{NavigationIssue::source, volume.status}, {}};
    const auto airStart =
        JoinedMovementSource::stateId(MovementSourceSlot::second, volume.initialState);
    const auto airEnd = JoinedMovementSource::stateId(MovementSourceSlot::second, volume.goalState);
    if (!airStart || !airEnd || (initial.support && *airStart == *airEnd))
        return {{NavigationIssue::invalidInput}, {}};
    auto source = std::make_unique<MixedSource>();
    source->ground = std::move(ground.source);
    source->volume = std::move(volume.source);
    MovementSource* worldSource = source->ground.get();
    std::size_t linkCount = 0;
    const auto connect = [&](SearchState from, SearchState to) {
        source->links[linkCount++] = {from, to, link.model, link.durations.front()};
    };
    if (initial.support) {
        connect(launch, *airStart);
    } else if (recovery) {
        // At most one world state and two recovery links. No copy of Ground
        // or Volume adjacency; both proposals receive the usual swept proof.
        source->observedStart.emplace(*source->ground, initial);
        worldSource = &*source->observedStart;
        start = source->observedStart->id();
        connect(start, *airStart);
        if (*airStart != *airEnd)
            connect(start, *airEnd);
    } else {
        start = *airStart;
    }
    connect(*airEnd, landing);
    const SourceRevision revision{attempt_, 1};
    auto joined = JoinedMovementSource::build({*worldSource, {}},
                                              {*source->volume, volumeGeometry.origin()},
                                              std::span(source->links).first(linkCount),
                                              body_,
                                              revision,
                                              context);
    if (!joined.source)
        return {{NavigationIssue::source, joined.status}, {}};
    source->joined.emplace(std::move(*joined.source));
    // The host has already consumed the profile selection in its sources.
    // Give the advanced-source builder the same navigation values only.
    const auto searchSettings = NavigationConfigurationBuilder()
                                    .common(configured_.values(), scene_.revision())
                                    .requestPolicy({})
                                    .resolve(revision, settings_.maximumStrategyKeyLength);
    if (!searchSettings.configuration)
        return {{NavigationIssue::invalidSettings}, {}};
    auto result = composer.configuration(*searchSettings.configuration)
                      .source(*source->joined, start, initial == terminal ? start : goal)
                      .build(initial, terminal, revision, *navigation_, memory_);
    if (result.plan)
        mixedSource_ = std::move(source);
    return result;
}
bool SceneJourney::plan(bool reverse) {
    return planAttempt(reverse, false);
}
bool SceneJourney::planAttempt(bool reverse, bool restarting) {
    if (requestedEdit_ || pendingEdit_ || host_.snapshot().owner
        || (execution_ && execution_->pending()))
        return false;
    if (attempt_ == std::numeric_limits<std::uint64_t>::max()) {
        fail("Attempt identity exhausted");
        return false;
    }
    // Explicit plans open their grants. A recovery replaces only the plan
    // and execution identity, with the same cumulative grants. Retiring the
    // old route releases its search/preview payload before another is built.
    const auto initial = host_.snapshot().state;
    const bool resume = settings_.mixed && !initial.support;
    retireRoute();
    if (!restarting) {
        externalDeparture_.reset();
        externalReverse_ = reverse;
        externalRerouteAllowed_ = settings_.rerouteAfterExternalRefusal;
        recovery_.reset();
        if (settings_.resumeAfterDeviation)
            recovery_.emplace(RecoveryIntent{scene_.revision(), reverse});
        navigation_.emplace(settings_.navigationWork);
        if (!resume)
            physical_.emplace(settings_.physicalWork);
    }
    problem_.clear();
    executionProblem_ = {};
    navigationReport_ = {};
    accumulated_ = 0;
    playing_ = false;
    simulationRunning_ = resume && simulationRunning_;
    next_ = 1;
    modelName_ = {};
    ++attempt_;
    try {
        const auto destination =
            (reverse ? scene_.definition().spawn : scene_.definition().goal)
            + (scene_.definition().domain == SceneDomain::volume ? Vec3{}
                                                                 : scene_.definition().origin);
        const auto& yaw = settings_.orientation;
        const auto terminal =
            supported(world_, destination, yaw ? (reverse ? yaw->spawn : yaw->goal) : 0);
        SearchRegistry search;
        NavigationBuilder composer;
        auto& planningWorld =
            externalDeparture_ ? static_cast<MovementWorld&>(*externalDeparture_) : world_;
        composer.body(body_, planningWorld).configuration(configured_).search(search);
        if (settings_.volume && !settings_.mixed) {
            const auto& volume = *settings_.volume;
            composer.volume(*scene_.volume().volume, volume.variants, volume.source);
        } else if (!settings_.mixed)
            composer.ground(
                *scene_.ground().mesh, world_, settings_.generation, settings_.sourceLimits);
        auto built = settings_.mixed
                         ? planMixed(composer, initial, terminal, reverse)
                         : composer.build(initial, terminal, {attempt_, 1}, *navigation_, memory_);
        navigationReport_.problem = built.problem;
        if (!built.plan) {
            fail("Navigation composition refused");
            return false;
        }
        plan_ = std::move(built.plan);
        navigationReport_ = plan_->report();
        phase_ = JourneyPhase::planning;
        return true;
    } catch (const std::exception& e) {
        fail(e.what());
        return false;
    }
}
const CatalogueMovement& SceneJourney::modelEntry(const MovementModel& model) const {
    for (const auto& selected : configured_.movements())
        if (selected.entry->choice().model.get() == &model)
            return *selected.entry;
    throw std::runtime_error("Unknown profile model");
}
std::size_t SceneJourney::modelIndex(const MovementModel& model) const {
    const auto style = std::find(modelKeys.begin(), modelKeys.end(), modelEntry(model).key());
    return style == modelKeys.end() ? 0 : static_cast<std::size_t>(style - modelKeys.begin());
}
std::size_t
SceneJourney::allowedModels(std::span<const std::string> keys,
                            std::span<std::shared_ptr<const MovementModel>> output) const {
    // K host permission keys, M selected movements: O(K*M) lookup, O(K) copied
    // handles into caller's fixed stack buffer; no geometry/program copy.
    std::size_t count{};
    for (const auto& key : keys) {
        const auto selected =
            std::find_if(configured_.movements().begin(),
                         configured_.movements().end(),
                         [&](const auto& value) { return value.entry->key() == key; });
        if (selected == configured_.movements().end() || count == output.size())
            throw std::runtime_error("Motion permission outside host profile");
        output[count++] = selected->entry->choice().model;
    }
    return count;
}
void SceneJourney::found() {
    if (externalDeparture_ && !currentExternalDeparture()) {
        fail("External departure observation changed during planning");
        return;
    }
    if (recovery_ && recovery_->inspection.phase == JourneyRecoveryPhase::replanning
        && (!recovery_->inspection.stop || !sameStop(*recovery_->inspection.stop, host_.snapshot())
            || recovery_->source != scene_.revision())) {
        fail("Observed recovery start changed during planning");
        return;
    }
    const auto* sequence = plan_->prepared();
    if (!sequence)
        throw std::runtime_error("Complete prepared sequence missing");
    proposal_ = JourneyProposal{sequence->revision(), sequence->phases().size(), sequence->cost()};
    if (settings_.smoothing.enabled) {
        // K allowed keys, M selected movements: O(K*M), O(M) fixed stack handles,
        // no per-phase lookup or copied model/geometry. Setup registry storage and
        // compiler work/scratch/output have their own contracts. Only this host's
        // admitted finite demo catalogue bounds the stack, never the kernel API.
        std::array<std::shared_ptr<const MovementModel>, modelKeys.size()> allowed{};
        const auto count = allowedModels(settings_.smoothing.models, allowed);
        SmoothingRegistry shortcuts;
        smoothing_ = plan_->smooth(shortcuts,
                                   {{attempt_, 1},
                                    std::span(allowed).first(count),
                                    {},
                                    sequence->revision(),
                                    settings_.smoothing.allowReshape},
                                   {attempt_, 2},
                                   *navigation_);
        navigationReport_ = plan_->report();
        if (!smoothing_->committed || smoothing_->problem.issue != NavigationIssue::none) {
            fail("Physical smoothing refused");
            return;
        }
        sequence = plan_->prepared();
        if (!sequence)
            throw std::runtime_error("Published smoothed sequence missing");
        proposal_ =
            JourneyProposal{sequence->revision(), sequence->phases().size(), sequence->cost()};
    }
    const auto phases = sequence->phases();
    if (settings_.gaze)
        gazeUnavailable_ = !gaze_.prepare(*sequence, *settings_.gaze);
    const auto maximumSegments = settings_.maximumPreviewBytes / sizeof(PredictionSegment);
    if (phases.size() > maximumSegments / settings_.previewSamplesPerAction)
        throw std::length_error("Prediction output byte limit");
    prediction_.reserve(phases.size() * settings_.previewSamplesPerAction);
    if (prediction_.capacity() > maximumSegments)
        throw std::length_error("Prediction retained byte limit");
    // A prepared phases, S display samples/phase: O(A*S) samples and bounded
    // retained segments, plus model/callback/allocator costs. The planner already
    // validated these candidates: no second source/path/preparation pipeline.
    // Display data never drives physical position or establishes completion.
    for (const auto& phase : phases) {
        // A phases, M selected models, S samples: style lookup O(A*M), not
        // O(A*S*M) inside sampling. O(1) temporary storage; physical sampling,
        // refcount/allocator costs are additional. Same host key/style mapping.
        const auto style = modelIndex(*phase.model);
        auto before = phase.candidate.request().initial.position;
        for (std::size_t i = 1; i <= settings_.previewSamplesPerAction; ++i) {
            const auto time = phase.candidate.request().duration
                              * (static_cast<double>(i) / settings_.previewSamplesPerAction);
            const auto sampled = sampleMovement(*phase.model,
                                                phase.candidate,
                                                time,
                                                world_,
                                                settings_.execution.maximumSamplingBytes,
                                                *navigation_,
                                                memory_);
            if (sampled.status != MovementStatus::ready)
                throw std::runtime_error("Prediction sampling refused");
            prediction_.push_back(
                {before + displayOrigin(), sampled.sample.position + displayOrigin(), style});
            before = sampled.sample.position;
        }
    }
    if (settings_.following.enabled) {
        std::array<std::shared_ptr<const MovementModel>, modelKeys.size()> allowed{};
        const auto count = allowedModels(settings_.following.models, allowed);
        following_ = plan_->follow(
            execution_,
            {attempt_, 1},
            {steering_,
             {{attempt_, 3}, sequence->revision(), std::span(allowed).first(count), {}},
             {attempt_, 4}},
            *navigation_);
        navigationReport_ = plan_->report();
        if (!following_->committed || following_->problem.issue != NavigationIssue::none) {
            fail("Path following admission refused");
            return;
        }
    } else {
        if (externalDeparture_)
            externalDeparture_->releaseFilter();
        if (!plan_->execution(execution_, {attempt_, 1}))
            throw std::runtime_error("Prepared execution transfer refused");
    }
    if (settings_.mixed && !host_.snapshot().state.support)
        physical_.emplace(settings_.physicalWork);
    retirePlanner();
    phase_ = JourneyPhase::ready;
}
void SceneJourney::synchronize() {
    const auto report = execution_->report();
    policy_ = report.policy;
    executionProblem_ = report.problem;
    next_ = report.movementIndex + 1;
    if (recovery_ && recovery_->inspection.phase != JourneyRecoveryPhase::cancelled) {
        auto& recovery = recovery_->inspection;
        const auto issue = report.problem.issue;
        const auto movement = report.problem.movement;
        const bool refusedConnection =
            report.recoveryNeeded && issue == ExecutionIssue::movementFailure
            && (movement == MovementStatus::refused || movement == MovementStatus::unsupported
                || movement == MovementStatus::missingData);
        if (report.interruptionRequested && recovery.phase != JourneyRecoveryPhase::braking
            && (issue == ExecutionIssue::deviation || refusedConnection)) {
            recovery.phase = JourneyRecoveryPhase::braking;
            recovery.trigger = report.problem;
        } else if (report.recoveryNeeded && !report.interruptionRequested)
            recovery.phase = JourneyRecoveryPhase::connecting;
    }
    if (report.phase == ExecutionPhase::completed) {
        if (!execution_->arrival()) {
            fail("Missing observed navigation arrival");
            return;
        }
        execution_.reset();
        ++next_;
        phase_ = JourneyPhase::arrived;
        playing_ = false;
        if (recovery_ && recovery_->inspection.phase != JourneyRecoveryPhase::cancelled)
            recovery_->inspection.phase = JourneyRecoveryPhase::arrived;
    } else if (report.phase == ExecutionPhase::interrupted) {
        if (externalRerouteAllowed_ && externalDeparture_) {
            const auto stopped = execution_->stopped();
            if (stopped && sameStop(*stopped, host_.snapshot())
                && externalDeparture_->confirmStop(*stopped) && restartExternal())
                return;
        }
        if (recovery_ && !recovery_->inspection.stop
            && recovery_->inspection.phase == JourneyRecoveryPhase::braking) {
            const auto stopped = execution_->stopped();
            if (stopped && sameStop(*stopped, host_.snapshot())
                && recovery_->source == scene_.revision() && !requestedEdit_ && !pendingEdit_
                && !navigation_->exhausted() && !physical_->exhausted()) {
                const bool playing = playing_;
                const bool simulating = simulationRunning_;
                recovery_->inspection.stop = stopped;
                recovery_->inspection.phase = JourneyRecoveryPhase::replanning;
                if (planAttempt(recovery_->reverse, true)) {
                    playing_ = playing;
                    simulationRunning_ = simulating;
                    return;
                }
                if (phase_ == JourneyPhase::failed)
                    return;
            }
        }
        if (recovery_ && recovery_->inspection.phase != JourneyRecoveryPhase::cancelled)
            recovery_->inspection.phase = JourneyRecoveryPhase::refused;
        execution_.reset();
        phase_ = JourneyPhase::stopped;
        playing_ = false;
    } else if (report.phase == ExecutionPhase::failed) {
        if (!restartExternal())
            fail("Movement execution failed");
    } else if (report.interruptionRequested) {
        phase_ = JourneyPhase::stopping;
    }
}
bool SceneJourney::restartExternal() {
    if (!externalRerouteAllowed_ || !currentExternalDeparture() || navigation_->exhausted()
        || physical_->exhausted())
        return false;
    externalRerouteAllowed_ = false;
    const auto playing = playing_;
    const auto simulating = simulationRunning_;
    if (planAttempt(externalReverse_, true)) {
        playing_ = playing;
        simulationRunning_ = simulating;
        return true;
    }
    return phase_ == JourneyPhase::failed;
}
bool SceneJourney::currentExternalDeparture() const noexcept {
    return externalDeparture_ && neighbor_
           && sameStop(externalDeparture_->observed(), host_.snapshot())
           && neighbor_->observationsAvailable(externalDeparture_->observed().time)
           && neighbor_->boundsRevision() == externalDeparture_->bounds();
}
void SceneJourney::settleCommand(const ExecutionReceipt& receipt) {
    const auto& pending = *execution_->pending();
    const auto kind = pending.kind();
    const bool connecting =
        kind == MovementCommandKind::transition && execution_->report().recoveryNeeded;
    std::optional<navigation_detail::RefusedDeparture> departure;
    if (externalRerouteAllowed_ && neighbor_ && !externalDeparture_
        && (kind == MovementCommandKind::begin || kind == MovementCommandKind::transition)
        && receipt.observation && receipt.execution == pending.execution()
        && receipt.sequence == pending.sequence() && pending.before().state.velocity == Vec3{}
        && sameObservation(pending.before(), *receipt.observation)) {
        if (const auto bounds = host_.externalDepartureRefusal(receipt))
            departure.emplace(world_, pending.before(), *bounds, pending.candidate());
    }
    const auto update = execution_->acknowledge(receipt);
    if (departure && update.event == ExecutionEvent::declined)
        externalDeparture_.emplace(std::move(*departure));
    if (!recovery_ || recovery_->inspection.phase == JourneyRecoveryPhase::cancelled
        || update.event != ExecutionEvent::began)
        return;
    auto& recovery = recovery_->inspection;
    if (connecting) {
        ++recovery.connections;
        recovery.phase =
            recovery.stop ? JourneyRecoveryPhase::restarted : JourneyRecoveryPhase::tracking;
    } else if (kind == MovementCommandKind::begin
               && recovery.phase == JourneyRecoveryPhase::replanning)
        recovery.phase = JourneyRecoveryPhase::restarted;
}
void SceneJourney::advance() {
    if (plan_) {
        navigationReport_ = plan_->advance(settings_.searchExpansionsPerTick);
        if (navigationReport_.phase == NavigationPhase::ready)
            found();
        else if (navigationReport_.phase != NavigationPhase::planning)
            fail("Navigation terminated without complete prepared route");
        return;
    }
    if (airborneIdle()) {
        WorkContext physical{*physical_, memory_};
        host_.idleTick(settings_.physicalStep, physical);
        return;
    }
    if (phase_ != JourneyPhase::ready && phase_ != JourneyPhase::executing
        && phase_ != JourneyPhase::stopping)
        return;
    if (!execution_)
        return;
    WorkContext physical{*physical_, memory_};
    // At most a zero-time begin/transition plus one physical interval; no retry.
    for (unsigned operation = 0; operation < 2; ++operation) {
        if (execution_->pending()) {
            if (host_.stopping())
                host_.safetyTick(settings_.physicalStep, physical);
            const auto pending = *execution_->pending();
            settleCommand(host_.reconcile(pending.execution(), pending.sequence(), physical));
            synchronize();
            break;
        }
        const auto proposal =
            execution_->propose(host_.observe(body_, physical), settings_.physicalStep);
        policy_ = proposal.update.report.policy;
        if (!proposal.command) {
            synchronize();
            break;
        }
        modelName_ = modelEntry(*proposal.command->model()).key();
        const auto& command = *proposal.command;
        command_ = JourneyCommand{command.execution(),
                                  command.sequence(),
                                  command.kind(),
                                  proposal.update.report.movementIndex
                                      + (command.kind() == MovementCommandKind::transition ? 1 : 0),
                                  command.candidate().request().initial.velocity,
                                  command.candidate().request().terminal.velocity,
                                  command.phaseFinal()};
        settleCommand(host_.submit(*proposal.command, physical));
        const auto began = proposal.command->kind() == MovementCommandKind::begin
                           || proposal.command->kind() == MovementCommandKind::transition;
        if (phase_ == JourneyPhase::ready)
            phase_ = JourneyPhase::executing;
        synchronize();
        if (!began || !execution_ || execution_->report().phase != ExecutionPhase::active)
            break;
    }
}
void SceneJourney::step() {
    try {
        advance();
        if (pendingEdit_ && !host_.snapshot().owner)
            publishEdit();
    } catch (const std::exception& e) {
        if ((neighbor_ || (recovery_ && phase_ == JourneyPhase::stopping))
            && host_.physicsProblem().issue != ExecutionIssue::none)
            executionProblem_ = host_.physicsProblem();
        fail(e.what());
    }
    refreshNeighbor();
}
void SceneJourney::play() noexcept {
    if (phase_ == JourneyPhase::ready || phase_ == JourneyPhase::executing
        || phase_ == JourneyPhase::stopping || airborneIdle()) {
        playing_ = true;
        simulationRunning_ = true;
    }
}
void SceneJourney::interrupt() noexcept {
    externalRerouteAllowed_ = false;
    if (recovery_ && (plan_ || execution_))
        recovery_->inspection.phase = JourneyRecoveryPhase::cancelled;
    if (plan_) {
        plan_->cancel();
        navigationReport_ = plan_->report();
        retirePlanner();
        phase_ = JourneyPhase::stopped;
        playing_ = false;
    } else if (execution_) {
        execution_->requestInterruption();
        phase_ = JourneyPhase::stopping;
        playing_ = true;
        simulationRunning_ = true;
    } else if (phase_ == JourneyPhase::ready) {
        phase_ = JourneyPhase::stopped;
        playing_ = false;
    }
}
bool SceneJourney::disturb(Vec3 impulse) {
    if (settings_.orientation || !execution_ || execution_->pending() || neighbor_ || requestedEdit_
        || pendingEdit_ || execution_->report().phase != ExecutionPhase::active || !impulse.finite()
        || impulse.length() > settings_.physics.maximumImpulseSpeed)
        return false;
    const auto observed = host_.snapshot();
    if (observed.owner != execution_->executionRevision()
        || observed.version == std::numeric_limits<std::uint64_t>::max()
        || (observed.state.support && impulse.y != 0)
        || !(observed.state.velocity + impulse).finite())
        return false;
    host_.impulse(impulse);
    return true;
}
void SceneJourney::frame(double elapsed) {
    if (requestedEdit_)
        stageEdit();
    const auto action = queued_;
    queued_ = JourneyAction::none;
    switch (action) {
        case JourneyAction::none:
            break;
        case JourneyAction::planForward:
            plan(false);
            break;
        case JourneyAction::planReverse:
            plan(true);
            break;
        case JourneyAction::play:
            play();
            break;
        case JourneyAction::pause:
            pause();
            break;
        case JourneyAction::step:
            pause();
            step();
            return;
        case JourneyAction::interrupt:
            interrupt();
            break;
    }
    if (phase_ == JourneyPhase::planning) {
        step();
        return;
    }
    if (!running())
        return;
    if (!advanceFrameClock(
            elapsed,
            settings_,
            accumulated_,
            [&] { return running(); },
            [&] { return host_.snapshot().time; },
            [&] { step(); }))
        fail("Invalid simulation clock");
}
bool SceneJourney::request(JourneyAction action) noexcept {
    if (action == JourneyAction::none || queued_ != JourneyAction::none || requestedEdit_
        || pendingEdit_)
        return false;
    queued_ = action;
    return true;
}
JourneyReport SceneJourney::report() const noexcept {
    const auto external = neighbor_
                              ? std::optional(ExternalInspection{
                                    lastNeighbor_ && lastNeighbor_->time == host_.snapshot().time,
                                    neighbor_->boundsRevision().has_value(),
                                    command_ ? host_.latestReceipt() : std::nullopt,
                                    externalDeparture_ && !externalDeparture_->filtering()})
                              : std::nullopt;
    return {phase_,
            running(),
            queued_ != JourneyAction::none || bool(requestedEdit_) || bool(pendingEdit_),
            navigationUsed(),
            physicalUsed(),
            accumulated_,
            next_,
            modelName_,
            problem_,
            navigationReport_.search,
            navigationReport_.problem.source,
            executionProblem_,
            navigationReport_.problem,
            proposal_,
            smoothing_,
            following_,
            policy_,
            command_,
            {},
            external,
            {},
            recovery_ ? std::optional{recovery_->inspection} : std::nullopt};
}
const char* journeyRecoveryPhaseName(JourneyRecoveryPhase phase) noexcept {
    switch (phase) {
        case JourneyRecoveryPhase::tracking:
            return "Surveillance";
        case JourneyRecoveryPhase::connecting:
            return "Raccord en cours";
        case JourneyRecoveryPhase::braking:
            return "Freinage";
        case JourneyRecoveryPhase::replanning:
            return "Recalcul";
        case JourneyRecoveryPhase::restarted:
            return "Reprise engagee";
        case JourneyRecoveryPhase::arrived:
            return "Arrivee confirmee";
        case JourneyRecoveryPhase::refused:
            return "Reprise refusee";
        case JourneyRecoveryPhase::cancelled:
            return "Intention annulee";
        case JourneyRecoveryPhase::waitingForDetail:
            return "Attente du detail regional";
    }
    return "Inconnu";
}
const char* journeyPhaseName(JourneyPhase phase) noexcept {
    switch (phase) {
        case JourneyPhase::idle:
            return "Au depart";
        case JourneyPhase::planning:
            return "Recherche";
        case JourneyPhase::ready:
            return "Pret";
        case JourneyPhase::executing:
            return "Execution";
        case JourneyPhase::stopping:
            return "Arret physique";
        case JourneyPhase::arrived:
            return "Arrivee observee";
        case JourneyPhase::stopped:
            return "Interrompu";
        case JourneyPhase::failed:
            return "Refus / erreur";
        case JourneyPhase::completed:
            return "Phases locales confirmees";
    }
    return "Inconnu";
}
const char* editPhaseName(EditPhase phase) noexcept {
    switch (phase) {
        case EditPhase::none:
            return "Aucune edition";
        case EditPhase::queued:
            return "Edition demandee";
        case EditPhase::waitingForStop:
            return "Edition : attente d'arret physique";
        case EditPhase::published:
            return "Edition publiee : planifier explicitement";
        case EditPhase::refused:
            return "Edition refusee, scene conservee";
    }
    return "Inconnu";
}
const char* editIssueName(EditIssue issue) noexcept {
    switch (issue) {
        case EditIssue::none:
            return "";
        case EditIssue::geometryLimit:
            return "Quota du brouillon geometrique";
        case EditIssue::buildOrDefinition:
            return "Definition ou construction Ground refusee";
        case EditIssue::settings:
            return "Reglages de parcours invalides";
        case EditIssue::bodyShape:
            return "La forme change le plan de contact du corps Ground";
        case EditIssue::bodyState:
            return "Etat physique non admissible dans le nouveau monde";
        case EditIssue::collision:
            return "Le corps actuel chevauche un nouvel obstacle";
        case EditIssue::allocation:
            return "Allocation du candidat refusee";
        case EditIssue::revisionExhausted:
            return "Identite de revision epuisee";
        case EditIssue::workLimit:
            return "Quota de verification du corps a la publication";
    }
    return "Inconnu";
}
} // namespace rgn::studio
