// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/projected_envelope.h"
#include "../detail/traffic_sample.h"
#include <algorithm>

namespace rgn {
TrafficResult evaluateOvertake(const AvoidancePopulation& population,
                               const SideGuide& guide,
                               const TrafficObservation& observed,
                               std::size_t slower,
                               SteeringSide side,
                               const OvertakeSettings& settings,
                               WorkBudget& work) noexcept {
    using namespace steering_detail;
    const auto sample = trafficSample(population, guide, observed, work);
    if (sample.status != SteeringStatus::ready)
        return {sample.status, {}};
    if (!nonnegativeTrafficSetting(settings.cruiseSpeed)
        || !nonnegativeTrafficSetting(settings.minimumSpeedAdvantage)
        || !nonnegativeTrafficSetting(settings.returnGap)
        || !nonnegativeTrafficSetting(settings.passing.minimumOffset)
        || !nonnegativeTrafficSetting(settings.passing.clearance)
        || settings.passing.minimumOffset == 0 || settings.passing.clearance == 0)
        return {SteeringStatus::invalidSettings, {}};
    if (!validSide(side))
        return {SteeringStatus::invalidInput, {}};
    const auto status = trafficPeer(sample, slower, work);
    if (status != SteeringStatus::ready)
        return {status, {}};
    const auto& peer = sample.actors[slower];
    const auto peerSpeed = dot(peer.observation.state.velocity, sample.basis.forward);
    if (!std::isfinite(peerSpeed))
        return {SteeringStatus::numericRange, {}};
    const auto advantage = settings.cruiseSpeed - std::max(0., peerSpeed);
    if (advantage <= 0 || advantage < settings.minimumSpeedAdvantage)
        return {SteeringStatus::ready, {}};
    const auto center = sidePlane(guide, sample.basis.left, 0);
    if (center.status != SteeringStatus::ready)
        return {center.status, {}};

    // A fixed number of 3D support projections, O(1) time and space with no
    // allocation. Only an observed whole-body gap unlocks the return.
    const auto behind = projectedGap(peer.envelope, sample.self->envelope, sample.basis.forward);
    const auto epoch = observed.guide.steering;
    if (!behind.valid())
        return {SteeringStatus::numericRange, {}};
    if (behind.lo >= settings.returnGap)
        return trafficPreference(
            sample, epoch, TrafficStage::returnToLane, settings.cruiseSpeed, center.normal);

    const auto offset =
        resolvePassingSide(guide,
                           observed.guide,
                           side,
                           observed.self,
                           {sample.self->observation, sample.self->envelope, peer.envelope, epoch},
                           settings.passing,
                           work);
    if (offset.status != SteeringStatus::ready)
        return {offset.status, {}};
    const auto sideAxis = sample.basis.left * (side == SteeringSide::left ? 1 : -1);
    const auto lateral = projectedGap(peer.envelope, sample.self->envelope, sideAxis);
    if (!lateral.valid())
        return {SteeringStatus::numericRange, {}};
    const bool clear = lateral.lo > 0;
    return trafficPreference(sample,
                             epoch,
                             clear ? TrafficStage::pass : TrafficStage::shiftToPass,
                             clear ? settings.cruiseSpeed : std::max(0., peerSpeed),
                             offset.normal);
}
} // namespace rgn
