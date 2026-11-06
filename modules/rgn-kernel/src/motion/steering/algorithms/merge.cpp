// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/projected_envelope.h"
#include "../detail/traffic_sample.h"
#include <algorithm>
#include <numeric>

namespace rgn {
TrafficResult evaluateMerge(const AvoidancePopulation& population,
                            const SideGuide& guide,
                            const TrafficObservation& observed,
                            MergeOpening opening,
                            const MergeSettings& settings,
                            WorkBudget& work) noexcept {
    using namespace steering_detail;
    const auto sample = trafficSample(population, guide, observed, work);
    if (sample.status != SteeringStatus::ready)
        return {sample.status, {}};
    if (!nonnegativeTrafficSetting(settings.minimumGap)
        || !nonnegativeTrafficSetting(settings.maximumSpeed)
        || !nonnegativeTrafficSetting(settings.speedTolerance) || !std::isfinite(settings.horizon)
        || settings.horizon <= 0 || settings.horizon > population.settings().horizon)
        return {SteeringStatus::invalidSettings, {}};
    if (opening.front == opening.rear)
        return {SteeringStatus::invalidInput, {}};
    for (const auto index : {opening.front, opening.rear}) {
        const auto status = trafficPeer(sample, index, work);
        if (status != SteeringStatus::ready)
            return {status, {}};
    }
    const auto& front = sample.actors[opening.front];
    const auto& rear = sample.actors[opening.rear];
    if (front.observation.body.value == rear.observation.body.value)
        return {SteeringStatus::invalidInput, {}};
    const auto center = sidePlane(guide, sample.basis.left, 0);
    if (center.status != SteeringStatus::ready)
        return {center.status, {}};

    // Two gap projections and two scalar endpoint constraints. O(1) work
    // and scratch, no allocation or scan of the population. The constant
    // speed estimate only ranks choices; trace admission checks actual motion.
    const auto axis = sample.basis.forward;
    const auto frontGap = projectedGap(sample.self->envelope, front.envelope, axis);
    const auto rearGap = projectedGap(rear.envelope, sample.self->envelope, axis);
    const auto frontSpeed = dot(front.observation.state.velocity, axis);
    const auto rearSpeed = dot(rear.observation.state.velocity, axis);
    const auto selfSpeed = dot(observed.self.state.velocity, axis);
    if (!frontGap.valid() || !rearGap.valid() || !std::isfinite(frontSpeed)
        || !std::isfinite(rearSpeed) || !std::isfinite(selfSpeed))
        return {SteeringStatus::numericRange, {}};
    if (frontGap.lo < settings.minimumGap || rearGap.lo < settings.minimumGap)
        return {SteeringStatus::ready, {}};
    const auto lower =
        std::max(0., rearSpeed - (rearGap.lo - settings.minimumGap) / settings.horizon);
    const auto upper = std::min(
        settings.maximumSpeed, frontSpeed + (frontGap.lo - settings.minimumGap) / settings.horizon);
    if (lower > upper)
        return {SteeringStatus::ready, {}};
    const auto speed = std::clamp(std::midpoint(frontSpeed, rearSpeed), lower, upper);
    const bool aligned = std::abs(selfSpeed - speed) <= settings.speedTolerance;
    return trafficPreference(sample,
                             observed.guide.steering,
                             aligned ? TrafficStage::joinFlow : TrafficStage::matchFlow,
                             speed,
                             aligned ? center.normal : std::nullopt);
}
} // namespace rgn
