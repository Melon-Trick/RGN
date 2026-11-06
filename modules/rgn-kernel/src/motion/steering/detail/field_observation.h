// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "steering_snapshot.h"
#include <rgn/motion/steering_field.h>

namespace rgn::steering_detail {
inline SteeringStatus checkFieldObservation(const SteeringFieldObservation& sample,
                                            const SteeringFieldObservation& current,
                                            WorkBudget& work) noexcept {
    if (!work.consume(1))
        return SteeringStatus::workLimit;
    const auto status = validateGuideEpoch(
        sample.epoch.steering, sample.epoch.guide, current.epoch.steering, current.epoch.guide);
    if (status != SteeringStatus::ready)
        return status;
    const auto& body = current.body;
    if (!body.body.value || !validSteeringRevision(body.source) || !body.version
        || !body.state.position.finite())
        return SteeringStatus::invalidInput;
    if (body.time != current.epoch.steering.time || !sameSteeringObservation(sample.body, body))
        return SteeringStatus::staleTarget;
    return SteeringStatus::ready;
}
inline SteeringStatus checkVectorSample(const SteeringVectorSample& sample,
                                        const SteeringFieldObservation& current,
                                        WorkBudget& work) noexcept {
    const auto status = checkFieldObservation(sample.observed, current, work);
    if (status != SteeringStatus::ready)
        return status;
    if (!sample.velocity)
        return SteeringStatus::missingFieldSample;
    return sample.velocity->finite() ? SteeringStatus::ready : SteeringStatus::numericRange;
}
inline SteeringFieldResult fieldVelocity(Vec3 velocity, SteeringEpoch epoch) noexcept {
    if (!velocity.finite())
        return {SteeringStatus::numericRange, {}};
    return {SteeringStatus::ready,
            SteeringDriveRequest{
                steeringAlgorithms::moveVelocity, SteeringVelocityTarget{velocity}, epoch}};
}
} // namespace rgn::steering_detail
