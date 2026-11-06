// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/response_interval.h"
#include "../detail/target_geometry.h"

namespace rgn::steering_detail {
SteeringStatus validateRendezvous(const SteeringInput& input,
                                  const SteeringSettings& settings,
                                  WorkContext& context) {
    if (!settings.rendezvousResponseTime)
        return SteeringStatus::invalidSettings;
    if (!compatibleResponse(input.interval, *settings.rendezvousResponseTime))
        return SteeringStatus::incompatibleInterval;
    if (!input.motion)
        return SteeringStatus::missingTargetMotion;
    return input.lead ? validateLeadTarget(input, settings, context) : SteeringStatus::ready;
}

SteeringVelocity
rendezvous(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    SteeringPredictedMotion reference{{}, input.motion->velocity, 0};
    if (input.lead) {
        const auto lead = propagateLead(
            {input.target, input.motion}, *input.epoch, *input.lead, *settings.prediction);
        if (!lead.prediction)
            return {lead.status, {}};
        reference = *lead.prediction;
    } else {
        const auto point = targetPoint(input);
        if (!point)
            return {SteeringStatus::numericRange, {}};
        reference.position = *point;
    }

    // Compare both positions at the same future epoch with a ballistic body
    // forecast. This feed-forward plus correction costs O(1) time and local
    // memory in 3D, with no allocation or retained history. Registry lookup,
    // velocity regulation and host trajectory validation are separate costs.
    const auto response = *settings.rendezvousResponseTime;
    if (reference.anticipation >= response)
        return {SteeringStatus::predictionHorizonExceeded, {}};
    const auto delta = reference.position - input.observed.position;
    const auto& velocity = input.observed.velocity;
    const auto time = reference.anticipation;
    const Vec3 gap{std::fma(-velocity.x, time, delta.x),
                   std::fma(-velocity.y, time, delta.y),
                   std::fma(-velocity.z, time, delta.z)};
    const auto preference = reference.velocity + gap / response;
    return preference.finite() ? SteeringVelocity{SteeringStatus::ready, preference}
                               : SteeringVelocity{SteeringStatus::numericRange, {}};
}
} // namespace rgn::steering_detail
