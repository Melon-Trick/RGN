// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/projected_envelope.h"
#include "../detail/side_guide.h"
#include <algorithm>

namespace rgn {
SidePreferenceResult resolvePassingSide(const SideGuide& guide,
                                        SideGuideEpoch expected,
                                        SteeringSide side,
                                        const MovementObservation& current,
                                        const PassingSample& sample,
                                        PassingSideSettings settings,
                                        WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    if (!steering_detail::validSide(side))
        return {SteeringStatus::invalidInput, {}};
    const auto status = steering_detail::validateSideGuide(guide, expected);
    if (status != SteeringStatus::ready)
        return {status, {}};
    if (!std::isfinite(settings.minimumOffset) || settings.minimumOffset <= 0
        || !std::isfinite(settings.clearance) || settings.clearance < 0)
        return {SteeringStatus::invalidSettings, {}};
    if (!steering_detail::validSteeringEpoch(sample.epoch) || !current.body.value
        || !current.version || !steering_detail::validSteeringRevision(current.source))
        return {SteeringStatus::invalidInput, {}};
    if (sample.epoch.frame != expected.steering.frame)
        return {SteeringStatus::incompatibleFrame, {}};
    if (sample.epoch.time != expected.steering.time || current.time != expected.steering.time
        || !steering_detail::sameSteeringObservation(sample.body, current))
        return {SteeringStatus::staleTarget, {}};
    const auto basis = steering_detail::frameBasis(guide.frame.forward, guide.frame.upHint);
    const auto center = Aabb::fromCorners(current.state.position, current.state.position);
    if (!basis || !center)
        return {SteeringStatus::invalidInput, {}};
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};

    const bool left = side == SteeringSide::left;
    const auto axis = basis->left * (left ? 1 : -1);
    const auto origin = *Aabb::fromCorners(guide.frame.origin, guide.frame.origin);
    const auto obstacleGap = steering_detail::projectedGap(sample.obstacleEnvelope, origin, axis);
    const auto bodyGap = steering_detail::projectedGap(*center, sample.bodyEnvelope, axis);
    using interval_detail::add;
    const auto required = add(add({-obstacleGap.hi, -obstacleGap.lo}, {-bodyGap.hi, -bodyGap.lo}),
                              {settings.clearance, settings.clearance});
    if (!required.valid())
        return {SteeringStatus::numericRange, {}};
    // Two fixed-size support projections, O(1) work/scratch. The larger of
    // requested offset, clearance and corridor entry stays on this side.
    // These snapshot envelopes size a preference. The movement owner verifies
    // the actual future shapes and trajectory.
    const auto entry = left ? guide.minimumOffset : -guide.maximumOffset;
    const auto offset = std::max({settings.minimumOffset, required.hi, entry});
    return steering_detail::sidePlane(guide, basis->left, left ? offset : -offset);
}
} // namespace rgn
