// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/steering_execution.h>
#include "phase_avoidance.h"

namespace rgn::navigation_detail {
// The common preparation owns trajectory checks and quotas. This scoped view
// selects the opted-in body check for the command's existing source.
class SteeringWorldView final : public MovementWorld {
public:
    SteeringWorldView(SteeringMovementWorld& world,
                      const SteeringLocomotionInput& input,
                      const PhaseAvoidance* avoidance = nullptr)
        : world_(world), input_(input), avoidance_(avoidance) {}
    SourceRevision revision() const noexcept override {
        return world_.revision();
    }
    Vec3 gravity() const noexcept override {
        return world_.gravity();
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        const auto checked = world_.validateSteering(input_, candidate, trajectory, context);
        if (static_cast<unsigned>(checked.status)
                > static_cast<unsigned>(MovementStatus::phaseLimit)
            || static_cast<unsigned>(checked.refusal)
                   > static_cast<unsigned>(MovementRefusal::endpoint))
            return {MovementStatus::invalidInput, MovementRefusal::none, {}, revision()};
        if (!avoidance_ || checked.status != MovementStatus::ready
            || checked.refusal != MovementRefusal::none
            || checked.coverage != MovementCoverage::wholeMovement
            || checked.source != candidate.sourceRevision() || checked.source != revision()
            || context.work.exhausted())
            return checked;
        return avoidance_->verify(candidate, trajectory, context);
    }

private:
    SteeringMovementWorld& world_;
    const SteeringLocomotionInput& input_;
    const PhaseAvoidance* avoidance_;
};
} // namespace rgn::navigation_detail
