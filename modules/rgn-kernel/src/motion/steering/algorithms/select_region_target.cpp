// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include <cmath>
#include <tuple>

namespace rgn {
SteeringRegionResult resolveSteeringRegion(const SteeringRegionObservation& region,
                                           Vec3 observedPosition,
                                           SteeringEpoch expected,
                                           WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    if (!region.position.finite() || !observedPosition.finite() || !region.epoch.frame.identity
        || !region.epoch.frame.revision || !expected.frame.identity || !expected.frame.revision
        || !region.revision.identity || !region.revision.revision
        || !std::isfinite(region.epoch.time) || !std::isfinite(expected.time)
        || (region.relation != PointRelation::inside && region.relation != PointRelation::outside))
        return {SteeringStatus::invalidInput, {}};
    if (region.epoch.frame != expected.frame)
        return {SteeringStatus::incompatibleFrame, {}};
    if (region.epoch.time != expected.time || region.position != observedPosition)
        return {SteeringStatus::staleTarget, {}};
    const auto resolved = [&](Vec3 position) {
        return SteeringRegionResult{
            SteeringStatus::ready,
            SteeringTargetObservation{
                position,
                SteeringTargetMotion{{},
                                     expected.frame,
                                     region.revision,
                                     expected.time,
                                     expected.time,
                                     SteeringTargetTimeModel::instantaneous}}};
    };
    if (region.relation == PointRelation::inside)
        return resolved(observedPosition);

    const Vec3* nearest = nullptr;
    double distance = 0;
    // N host candidates, O(N) work with one credit per point, O(1) scratch
    // and no retained list. No geometric projection, rerouting or callbacks.
    const auto coordinates = [](const Vec3& point) { return std::tie(point.x, point.y, point.z); };
    for (const auto& candidate : region.candidates) {
        if (!work.consume(1))
            return {SteeringStatus::workLimit, {}};
        if (!candidate.finite())
            return {SteeringStatus::invalidInput, {}};
        const auto separation = (candidate - observedPosition).length();
        if (!std::isfinite(separation))
            return {SteeringStatus::numericRange, {}};
        if (!nearest || separation < distance
            || (separation == distance && coordinates(candidate) < coordinates(*nearest))) {
            nearest = &candidate;
            distance = separation;
        }
    }
    return nearest ? resolved(*nearest)
                   : SteeringRegionResult{SteeringStatus::missingRegionCandidate, {}};
}
} // namespace rgn
