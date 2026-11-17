// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include "../../movement/detail/validation.h"
#include "steering_world.h"

namespace rgn::navigation_detail {
// Scoped composition for preparation only. Source/physics remain the host's,
// and the common preparation attempt owns trajectory callbacks and its quota.
class PhaseWorld final : public MovementWorld {
public:
    PhaseWorld(MovementWorld& world,
               const MovementPhasePolicy& policy,
               const MovementPhaseContext& phase,
               const SteeringPhaseTarget* steering)
        : world_(world), policy_(policy), phase_(phase), steering_(steering) {}
    SourceRevision revision() const noexcept override {
        return world_.revision();
    }
    Vec3 gravity() const noexcept override {
        return world_.gravity();
    }
    MovementPoseSample samplePose(SourceRevision model,
                                  const MovementRequest& request,
                                  double elapsed,
                                  WorkContext& context) override {
        return world_.samplePose(model, request, elapsed, context);
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& work) override {
        const auto body = movement_detail::checkedValidation(
            trajectory, validateBody(candidate, trajectory, work));
        if (body.status != MovementStatus::ready || body.refusal != MovementRefusal::none
            || body.coverage != MovementCoverage::wholeMovement
            || body.source != candidate.sourceRevision() || revision() != body.source)
            return body;
        const auto admitted = policy_.validatePrepared(phase_, candidate, trajectory, work);
        if (static_cast<unsigned>(admitted.status)
                > static_cast<unsigned>(MovementStatus::phaseLimit)
            || static_cast<unsigned>(admitted.refusal)
                   > static_cast<unsigned>(MovementRefusal::endpoint))
            return {
                MovementStatus::invalidInput, MovementRefusal::none, body.coverage, body.source};
        return admitted;
    }

private:
    MovementBodyCheck validateBody(const MovementCandidate& candidate,
                                   MovementTrajectory& trajectory,
                                   WorkContext& work) {
        if (!steering_)
            return world_.validate(candidate, trajectory, work);
        const SteeringLocomotionInput input{
            phase_.observation,
            steering_->limits,
            steering_->facing ? &*steering_->facing : nullptr,
            steering_->velocity,
            steering_->angularVelocity,
            candidate.request().duration,
            &phase_.guide.phases()[phase_.phase].candidate.request().terminal};
        navigation_detail::SteeringWorldView view(*steering_->world, input);
        return view.validate(candidate, trajectory, work);
    }

    MovementWorld& world_;
    const MovementPhasePolicy& policy_;
    const MovementPhaseContext& phase_;
    const SteeringPhaseTarget* steering_;
};
} // namespace rgn::navigation_detail
