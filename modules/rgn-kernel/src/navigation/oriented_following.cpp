// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/oriented_following.h"
#include "steering_status.h"
#include <array>
#include <cmath>

namespace rgn::navigation_detail {
bool validOrientedFollowing(const PathFollowingSettings& settings,
                            std::span<const double> weights,
                            const PathSteeringAxes& axes) noexcept {
    const bool hasTangent = !axes.tangential.empty();
    return settings.strategy.empty() && settings.lookAheadDistance == 0
           && !settings.maximumLookAheadPhases && !settings.avoidance && weights.empty()
           && std::isfinite(settings.maximumPhaseCost) && settings.maximumPhaseCost >= 0
           && !axes.facing.empty() && hasTangent == axes.tangentNormal.has_value()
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
    const SteeringEpoch epoch{frame_, observation.time};
    if (world_.steeringFrame() != frame_) {
        target.endpoint = {MovementStatus::stale, MovementRefusal::none, {}};
        return;
    }
    target.endpoint = {MovementStatus::ready, MovementRefusal::none, guide.terminal};
    if (!editable && observation.state.hostState == guide.initial.hostState)
        return;
    SteeringPhaseTarget proof{&world_,
                              observation.body,
                              observation.source,
                              observation.version,
                              epoch,
                              limits,
                              {},
                              {},
                              {}};
    if (!editable) {
        target.steering = proof;
        return;
    }
    if (!work.work.consume(1)) {
        target.endpoint = {MovementStatus::workLimit, MovementRefusal::none, {}};
        return;
    }
    // At most one snapshot, three axis lookups and one endpoint query per
    // phase. O(1) local values, no retained snapshot or guide copy. Key lookup
    // is O(K log R) for key length K and R registry entries. Host and physical
    // validation costs are separately charged under the same budget.
    const auto snapshot = world_.observeSteering(observation, work);
    if (snapshot.status != MovementStatus::ready) {
        target.endpoint = {snapshot.status, MovementRefusal::none, {}};
        return;
    }
    if (!snapshot.observation) {
        target.endpoint = {MovementStatus::invalidInput, MovementRefusal::none, {}};
        return;
    }
    const auto& observed = *snapshot.observation;
    if (observed.body.value != observation.body.value || observed.source != observation.source
        || observed.version != observation.version || observed.facing.epoch != epoch
        || world_.steeringFrame() != frame_ || world_.revision() != observation.source) {
        target.endpoint = {MovementStatus::stale, MovementRefusal::none, {}};
        return;
    }
    std::optional<SteeringTarget> facingTarget;
    if (facingTarget_ == PathFacingTarget::independent) {
        if (!observed.facingTarget) {
            target.endpoint = {MovementStatus::missingData, MovementRefusal::none, {}};
            return;
        }
        const auto& observedTarget = *observed.facingTarget;
        facingTarget = SteeringTarget{observedTarget.position,
                                      observedTarget.motion ? &*observedTarget.motion : nullptr};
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
        composition, observation.state, guide.duration, limits, work.work, work.memory, epoch);
    const auto status = movementStatus(preference.status);
    if (status != MovementStatus::ready) {
        target.endpoint = {status, MovementRefusal::none, {}};
        return;
    }
    out.targetPoint = observed.target;
    out.preference = preference.velocity;
    if (!work.work.consume(1)) {
        target.endpoint = {MovementStatus::workLimit, MovementRefusal::none, {}};
        return;
    }
    proof.facing = observed.facing;
    proof.velocity = preference.velocity;
    proof.angularVelocity = preference.angularVelocity;
    ++out.statistics.attempts;
    target.endpoint = world_.resolveSteering({observation,
                                              limits,
                                              &*proof.facing,
                                              proof.velocity,
                                              proof.angularVelocity,
                                              guide.duration,
                                              &guide.terminal},
                                             work);
    if (world_.steeringFrame() != frame_ || world_.revision() != observation.source)
        target.endpoint = {MovementStatus::stale, MovementRefusal::none, {}};
    if (target.endpoint.status == MovementStatus::ready)
        target.steering = proof;
}
}
