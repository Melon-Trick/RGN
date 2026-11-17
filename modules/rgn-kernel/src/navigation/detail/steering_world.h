// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/steering_execution.h>
#include "phase_avoidance.h"
#include "../../movement/detail/validation.h"

namespace rgn::navigation_detail {
// The common preparation owns trajectory checks and quotas. This scoped view
// selects the opted-in body check for the command's existing source.
class SteeringWorldView final : public MovementWorld {
public:
    SteeringWorldView(SteeringMovementWorld& world,
                      const SteeringLocomotionInput& input,
                      const PhaseAvoidance* avoidance = nullptr,
                      std::optional<SourceRevision> boundary = {})
        : world_(world), input_(input), avoidance_(avoidance), boundary_(boundary) {}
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
                               WorkContext& context) override {
        if (input_.passiveTranslation
            && (candidate.program().initialVelocityChange != Vec3{}
                || candidate.program().terminalVelocityChange != Vec3{}))
            return {MovementStatus::unsupported, MovementRefusal::capability, {}, revision()};
        auto checked = input_.passiveTranslation
                           ? world_.validateCoasting(input_, candidate, trajectory, context)
                           : world_.validateSteering(input_, candidate, trajectory, context);
        if (static_cast<unsigned>(checked.status)
                > static_cast<unsigned>(MovementStatus::phaseLimit)
            || static_cast<unsigned>(checked.refusal)
                   > static_cast<unsigned>(MovementRefusal::endpoint))
            return {MovementStatus::invalidInput, MovementRefusal::none, {}, revision()};
        const auto valid = [&] {
            checked = movement_detail::checkedValidation(trajectory, checked);
            return checked.status == MovementStatus::ready
                   && checked.refusal == MovementRefusal::none
                   && checked.coverage == MovementCoverage::wholeMovement
                   && checked.source == candidate.sourceRevision() && checked.source == revision();
        };
        if (avoidance_ && valid())
            checked = avoidance_->verify(candidate, trajectory, context);
        if (boundary_ && valid()) {
            if (!context.work.consume(1))
                return {MovementStatus::workLimit, MovementRefusal::none, {}, checked.source};
            auto status =
                world_.validateSteeringBoundary(input_, candidate, trajectory, *boundary_, context);
            if (static_cast<unsigned>(status) > static_cast<unsigned>(MovementStatus::phaseLimit))
                status = MovementStatus::invalidInput;
            checked.status = status;
            if (status == MovementStatus::unsupported)
                checked.refusal = MovementRefusal::capability;
        }
        return checked;
    }

private:
    SteeringMovementWorld& world_;
    const SteeringLocomotionInput& input_;
    const PhaseAvoidance* avoidance_;
    std::optional<SourceRevision> boundary_;
};
} // namespace rgn::navigation_detail
