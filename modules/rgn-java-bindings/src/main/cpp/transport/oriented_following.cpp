// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "movement/trajectory.h"
#include "steering_wire.h"

namespace rgn_java {
namespace {
using namespace rgn;

bool validTarget(const RgnSteeringOwnedTarget& target) noexcept {
    return !target.reserved && target.hasMotion <= 1
           && steering_wire::validMotion(target.hasMotion ? &target.motion : nullptr);
}

SteeringTargetObservation ownedTarget(const RgnSteeringOwnedTarget& value) noexcept {
    std::optional<SteeringTargetMotion> motion;
    const auto target =
        steering_wire::target({value.position, value.hasMotion ? &value.motion : nullptr}, motion);
    return {target.position, motion};
}

struct LocomotionWire {
    LocomotionWire(const SteeringLocomotionInput& input, SourceRevision frame) noexcept
        : value{wireObservation(input.observation),
                steering_wire::wireRevision(frame),
                nullptr,
                nullptr,
                nullptr,
                nullptr,
                input.duration,
                input.limits.maximumSpeed,
                input.limits.maximumAcceleration,
                input.limits.facing ? input.limits.facing->maximumAngularSpeed : 0,
                input.limits.facing ? input.limits.facing->maximumAngularAcceleration : 0} {
        if (const auto* facing = input.facing) {
            facing_ = {wire(facing->forward),
                       wire(facing->angularVelocity),
                       steering_wire::wireEpoch(facing->epoch),
                       nullptr};
            if (facing->upHint) {
                up_ = wire(*facing->upHint);
                facing_.upHint = &up_;
            }
            value.facing = &facing_;
        }
        if (input.velocity) {
            velocity_ = wire(*input.velocity);
            value.velocity = &velocity_;
        }
        if (input.angularVelocity) {
            angular_ = wire(*input.angularVelocity);
            value.angularVelocity = &angular_;
        }
        if (input.terminalSpeedLimit)
            value.terminalSpeedLimit = &*input.terminalSpeedLimit;
    }
    LocomotionWire(const LocomotionWire&) = delete;
    LocomotionWire& operator=(const LocomotionWire&) = delete;

    RgnSteeringLocomotion value;

private:
    RgnSteeringFacingObservation facing_{};
    RgnVec3 up_{}, velocity_{}, angular_{};
};

MovementPoseSample sampleHostPose(RgnSampleFollowingPose sample,
                                  void* user,
                                  SourceRevision model,
                                  const MovementRequest& request,
                                  double time,
                                  WorkContext& context) {
    const RgnFollowingPoseRequest query{{model.identity, model.revision},
                                        wire(request.initial),
                                        wire(request.terminal),
                                        request.body.value,
                                        request.duration};
    uint64_t hostState{}, spent{};
    const auto result =
        sample(user, &query, time, &hostState, context.work.limit() - context.work.used(), &spent);
    if (!context.work.consume(spent))
        return {MovementStatus::workLimit, {}};
    return {movementCallbackStatus(result), hostState};
}

class HostPoseSampler final : public MovementPoseSampler {
public:
    HostPoseSampler(RgnSampleFollowingPose sample, void* user) noexcept
        : sample_(sample), user_(user) {}

    MovementPoseSample sample(SourceRevision model,
                              const MovementRequest& request,
                              double time,
                              WorkContext& context) const override {
        return sampleHostPose(sample_, user_, model, request, time, context);
    }

private:
    RgnSampleFollowingPose sample_;
    void* user_;
};
} // namespace

std::shared_ptr<const rgn::MovementPoseSampler>
followingPoseSampler(NavigationOpenOptions options) {
    if (!options.oriented)
        return {};
    const auto& host = options.oriented->live;
    return std::make_shared<const HostPoseSampler>(host.samplePose, host.poseUser);
}

void HostWorld::configureFollowing(const RgnOrientedFollowingHost& host) {
    following_ = std::make_unique<const RgnOrientedFollowingHost>(host);
}

void HostWorld::configureSnapshotPose(const RgnSnapshotPoseHost& host) {
    snapshotPose_ = std::make_unique<const RgnSnapshotPoseHost>(host);
}

MovementPoseSample HostWorld::samplePose(SourceRevision model,
                                         const MovementRequest& request,
                                         double time,
                                         WorkContext& context) {
    if (snapshotPose_)
        return sampleHostPose(
            snapshotPose_->sample, snapshotPose_->user, model, request, time, context);
    return following_ && following_->samplePose
               ? sampleHostPose(
                     following_->samplePose, following_->poseUser, model, request, time, context)
               : MovementPoseSample{MovementStatus::unsupported, {}};
}

rgn::SourceRevision HostWorld::steeringFrame() const noexcept {
    return following_ ? rgn_java::revision(following_->frame) : SourceRevision{};
}

rgn::PathSteeringObservationResult HostWorld::observeSteering(const MovementObservation& observed,
                                                              WorkContext& context) {
    if (!following_)
        return {MovementStatus::unsupported, {}};
    const auto body = wireObservation(observed);
    RgnFollowingObservation output{};
    uint64_t spent{};
    const auto status = following_->observe(
        following_->user, &body, &output, context.work.limit() - context.work.used(), &spent);
    if (!context.work.consume(spent))
        return {MovementStatus::workLimit, {}};
    if (status != rgnReady)
        return {movementCallbackStatus(status), {}};
    if (output.reserved || output.hasUpHint > 1 || output.hasFacingTarget > 1
        || output.hasPrediction > 1 || !validTarget(output.target)
        || (output.hasFacingTarget && !validTarget(output.facingTarget)))
        return {MovementStatus::invalidInput, {}};

    // A fixed-size snapshot is copied to native values in O(1) time and
    // stack space. No callback memory or additional host query is retained.
    const auto target = ownedTarget(output.target);
    PathSteeringObservation result{
        {output.body},
        rgn_java::revision(output.source),
        output.version,
        {vector(output.forward),
         vector(output.angularVelocity),
         steering_wire::epoch(output.epoch),
         output.hasUpHint ? std::optional{vector(output.upHint)} : std::nullopt},
        target.position,
        target.motion};
    if (output.hasFacingTarget)
        result.facingTarget = ownedTarget(output.facingTarget);
    if (output.hasPrediction) {
        const auto& prediction = output.prediction;
        result.displacementPrediction = {vector(prediction.displacement),
                                         prediction.horizon,
                                         steering_wire::epoch(prediction.epoch)};
    }
    return {MovementStatus::ready, result};
}

rgn::MovementEndpointResult HostWorld::resolveSteering(const SteeringLocomotionInput& input,
                                                       WorkContext& context) {
    if (!following_ || !following_->resolve)
        return {MovementStatus::unsupported, MovementRefusal::capability, {}};
    const LocomotionWire request(input, steeringFrame());
    if (!input.guideEndpoint)
        return {MovementStatus::invalidInput, {}, {}};
    const auto guide = wire(*input.guideEndpoint);
    RgnState endpoint{};
    uint64_t spent{};
    const auto available = context.work.limit() - context.work.used();
    const auto status =
        following_->resolve(following_->user, &request.value, &guide, &endpoint, available, &spent);
    if (!context.work.consume(spent))
        return {MovementStatus::workLimit, {}, {}};
    if (status != rgnReady)
        return {movementCallbackStatus(status),
                status == rgnCollision ? MovementRefusal::collision : MovementRefusal::none,
                {}};
    if (!valid(endpoint))
        return {MovementStatus::invalidInput, {}, {}};
    return {MovementStatus::ready, {}, state(endpoint)};
}
rgn::MovementBodyCheck HostWorld::validateSteering(const SteeringLocomotionInput& input,
                                                   const MovementCandidate& candidate,
                                                   MovementTrajectory& trajectory,
                                                   WorkContext& context) {
    const auto source = revision_;
    if (!following_ || !following_->validate || TrajectoryScope::busy())
        return {MovementStatus::unsupported, MovementRefusal::capability, {}, source};
    const TrajectoryScope borrowed(trajectory, candidate, source, context);
    const auto token = borrowed.token();
    if (!token)
        return {MovementStatus::numericRange, {}, {}, source};
    const LocomotionWire request(input, steeringFrame());
    const auto phase = wire(candidate);
    RgnSteeringPhaseProof proof{};
    uint64_t spent{};
    const auto callbackStatus = following_->validate(following_->user,
                                                     &request.value,
                                                     &phase,
                                                     token,
                                                     &proof,
                                                     context.work.limit() - context.work.used(),
                                                     &spent);
    if (!context.work.consume(spent))
        return {MovementStatus::workLimit, {}, {}, source};
    const auto status = borrowed.outcome(callbackStatus);
    if (status != rgnReady)
        return {movementCallbackStatus(status),
                status == rgnCollision ? MovementRefusal::collision : MovementRefusal::none,
                {},
                source};
    if (proof.reserved || proof.coverage > rgnSteeringWholeMovement)
        return {MovementStatus::invalidInput, {}, {}, source};
    return {MovementStatus::ready,
            {},
            proof.coverage == rgnSteeringWholeMovement ? MovementCoverage::wholeMovement
                                                       : MovementCoverage::endpoints,
            rgn_java::revision(proof.source)};
}
} // namespace rgn_java
