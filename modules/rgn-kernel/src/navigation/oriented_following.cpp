// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/oriented_following.h"
#include "path_preparation.h"
#include "steering_status.h"
#include <array>
#include <cmath>

namespace rgn {
std::optional<SourceRevision> requiredFollowingFrame(const NavigationSettings& settings) noexcept {
    if (!settings.following || !settings.following->oriented)
        return {};
    return settings.following->oriented->frame;
}

NavigationIssue followingWorldIssue(std::optional<SourceRevision> requiredFrame,
                                    SourceRevision liveFrame,
                                    bool planningPoseAvailable) noexcept {
    if (!requiredFrame)
        return NavigationIssue::none;
    if (!liveFrame.identity || !liveFrame.revision || !planningPoseAvailable)
        return NavigationIssue::unsupported;
    return liveFrame == *requiredFrame ? NavigationIssue::none : NavigationIssue::stale;
}
}

namespace rgn::navigation_detail {
void requireFollowingWorld(const NavigationSettings& settings,
                           const MovementWorld& current,
                           const MovementWorld* snapshot) {
    const auto requiredFrame = requiredFollowingFrame(settings);
    if (!requiredFrame)
        return;
    // O(1) capability and revision checks before source preparation. The host
    // supplies the frame read and subsequent budgeted pose samples separately.
    const auto* world = dynamic_cast<const SteeringFollowingWorld*>(&current);
    const bool planningPose = !snapshot || snapshot->samplesPose();
    const auto frame = world && planningPose ? world->steeringFrame() : SourceRevision{};
    const auto issue = followingWorldIssue(requiredFrame, frame, planningPose);
    require(issue == NavigationIssue::none, issue);
}

bool validOrientedFollowing(const PathFollowingSettings& settings,
                            std::span<const double> weights,
                            const PathSteeringAxes& axes,
                            bool usesProgram) noexcept {
    const bool hasTangent = !axes.tangential.empty();
    const bool validSelection =
        settings.strategy.empty() && !usesProgram
            ? !settings.adaptive && settings.lookAheadDistance == 0
                  && !settings.maximumLookAheadPhases && weights.empty() && !settings.avoidance
                  && std::isfinite(settings.maximumPhaseCost) && settings.maximumPhaseCost >= 0
            : validPathFollowingSettings(settings, usesProgram) && !weights.empty()
                  && axes.radial.empty() && !hasTangent
                  && axes.facingTarget == PathFacingTarget::independent;
    return validSelection && !settings.maximumRecoveryPhases && !axes.facing.empty()
           && hasTangent == axes.tangentNormal.has_value()
           && (!axes.frame
               || (axes.frame->identity && axes.frame->revision
                   && (!settings.avoidance || settings.avoidance->frame == *axes.frame)))
           && (axes.facingTarget == PathFacingTarget::translation
               || axes.facingTarget == PathFacingTarget::independent)
           && (!axes.tangentNormal || axes.tangentNormal->unit())
           && (!axes.facingNormal || axes.facingNormal->unit())
           && (!axes.reversalAxis || axes.reversalAxis->unit());
}

MovementStatus validateFollowingAxes(const PathSteeringAxes& axes,
                                     const SteeringRegistry& registry,
                                     std::size_t maximumKeyBytes,
                                     WorkBudget& work) noexcept {
    const std::array keys{std::pair{axes.radial, SteeringAxis::radial},
                          std::pair{axes.tangential, SteeringAxis::tangential},
                          std::pair{axes.facing, SteeringAxis::angular}};
    for (const auto& [key, axis] : keys) {
        if (key.size() > maximumKeyBytes)
            return MovementStatus::phaseLimit;
        if (!work.consume(key.size()))
            return MovementStatus::workLimit;
        if (!key.empty() && !registry.contains(key, axis))
            return MovementStatus::unsupported;
    }
    return MovementStatus::ready;
}

OrientedFollowing::OrientedFollowing(SteeringFollowingWorld& world,
                                     SourceRevision frame,
                                     const PathSteeringAxes& axes,
                                     std::pmr::memory_resource& memory)
    : world_(world), frame_(frame), radial_(axes.radial, &memory),
      tangential_(axes.tangential, &memory), facing_(axes.facing, &memory),
      tangentNormal_(axes.tangentNormal), facingNormal_(axes.facingNormal),
      reversalAxis_(axes.reversalAxis), facingTarget_(axes.facingTarget) {}

void OrientedFollowing::evaluate(PathFollowingEvaluation& out,
                                 const MovementPhaseContext& phase,
                                 const MovementRequest& guide,
                                 bool editable,
                                 const SteeringRegistry& registry,
                                 const SteeringSettings& limits,
                                 WorkContext& work) const {
    auto& target = out.target;
    const auto& observation = phase.observation;
    if (world_.steeringFrame() != frame_) {
        target.endpoint = {MovementStatus::stale, MovementRefusal::none, {}};
        return;
    }
    target.endpoint = {MovementStatus::ready, MovementRefusal::none, guide.terminal};
    if (!editable && observation.state.hostState == guide.initial.hostState)
        return;
    if (!editable) {
        target.steering = proof(observation, limits);
        return;
    }
    auto preferred = prefer(observation, guide.duration, registry, limits, work);
    if (!preferred.target) {
        target.endpoint = {preferred.status, MovementRefusal::none, {}};
        return;
    }
    const auto& selected = *preferred.target;
    out.targetPoint = preferred.translationTarget;
    out.preference = selected.velocity;
    if (!work.work.consume(1)) {
        target.endpoint = {MovementStatus::workLimit, MovementRefusal::none, {}};
        return;
    }
    ++out.statistics.attempts;
    target.endpoint = resolve({observation,
                               limits,
                               &*selected.facing,
                               selected.velocity,
                               selected.angularVelocity,
                               guide.duration,
                               &guide.terminal},
                              work);
    if (target.endpoint.status == MovementStatus::ready)
        target.steering = std::move(preferred.target);
}

SteeringPhaseTarget OrientedFollowing::proof(const MovementObservation& observation,
                                             const SteeringSettings& limits) const {
    return {&world_,
            observation.body,
            observation.source,
            observation.version,
            {frame_, observation.time},
            limits,
            {},
            {},
            {}};
}

OrientedPreference OrientedFollowing::prefer(const MovementObservation& observation,
                                             double duration,
                                             const SteeringRegistry& registry,
                                             const SteeringSettings& limits,
                                             WorkContext& work,
                                             std::optional<Vec3> guideTarget) const {
    if (world_.steeringFrame() != frame_)
        return {MovementStatus::stale, {}};
    if (!work.work.consume(1))
        return {MovementStatus::workLimit, {}};
    auto selected = proof(observation, limits);
    // One snapshot and up to three lookups in O(K log R) for key length K
    // and R strategies. O(1) local values and no retained snapshot. Host
    // work and registry scratch remain separately charged.
    const auto snapshot = world_.observeSteering(observation, work);
    if (snapshot.status != MovementStatus::ready)
        return {snapshot.status, {}};
    if (!snapshot.observation)
        return {MovementStatus::invalidInput, {}};
    const auto& observed = *snapshot.observation;
    if (observed.body.value != observation.body.value || observed.source != observation.source
        || observed.version != observation.version || observed.facing.epoch != selected.epoch
        || world_.steeringFrame() != frame_ || world_.revision() != observation.source)
        return {MovementStatus::stale, {}};
    std::optional<SteeringTarget> facingTarget;
    if (facingTarget_ == PathFacingTarget::independent) {
        if (observed.facingTarget)
            facingTarget = observed.facingTarget->view();
        else if (guideTarget)
            facingTarget = SteeringTarget{*guideTarget};
        else
            return {MovementStatus::missingData, {}};
    }
    const SteeringComposition composition{
        {observed.target, observed.targetMotion ? &*observed.targetMotion : nullptr},
        radial_.empty() ? std::nullopt : std::optional<std::string_view>{radial_},
        tangential_.empty() ? std::nullopt : std::optional<std::string_view>{tangential_},
        tangentNormal_,
        SteeringFacingRequest{facing_,
                              &observed.facing,
                              facingNormal_,
                              reversalAxis_,
                              facingTarget,
                              observed.displacementPrediction ? &*observed.displacementPrediction
                                                              : nullptr}};
    const auto preference = registry.compose(
        composition, observation.state, duration, limits, work.work, work.memory, selected.epoch);
    const auto status = movementStatus(preference.status);
    if (status != MovementStatus::ready)
        return {status, {}};
    selected.facing = observed.facing;
    selected.velocity = preference.velocity;
    selected.angularVelocity = preference.angularVelocity;
    return {MovementStatus::ready, selected, observed.target};
}

MovementEndpointResult OrientedFollowing::resolve(const SteeringLocomotionInput& input,
                                                  WorkContext& work) const {
    if (world_.steeringFrame() != frame_ || world_.revision() != input.observation.source)
        return {MovementStatus::stale, MovementRefusal::none, {}};
    const auto endpoint = world_.resolveSteering(input, work);
    if (world_.steeringFrame() != frame_ || world_.revision() != input.observation.source)
        return {MovementStatus::stale, MovementRefusal::none, {}};
    return endpoint;
}
}
