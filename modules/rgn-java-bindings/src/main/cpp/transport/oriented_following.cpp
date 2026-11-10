// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "steering_phase_host.h"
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

} // namespace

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

namespace {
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
    return following_ ? resolveHostSteering(input,
                                            steeringFrame(),
                                            context,
                                            following_->user,
                                            nullptr,
                                            following_->resolve)
                      : MovementEndpointResult{
                            MovementStatus::unsupported, MovementRefusal::capability, {}};
}

rgn::MovementBodyCheck HostWorld::validateSteering(const SteeringLocomotionInput& input,
                                                   const MovementCandidate& candidate,
                                                   MovementTrajectory& trajectory,
                                                   WorkContext& context) {
    return following_
               ? validateHostSteering(input,
                                      candidate,
                                      trajectory,
                                      context,
                                      revision_,
                                      steeringFrame(),
                                      following_->validate,
                                      following_->user)
               : MovementBodyCheck{
                     MovementStatus::unsupported, MovementRefusal::capability, {}, revision_};
}
} // namespace rgn_java
