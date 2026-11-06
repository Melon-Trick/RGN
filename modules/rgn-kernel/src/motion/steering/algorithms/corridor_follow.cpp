// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/section_target.h"
#include "../detail/steering_snapshot.h"

namespace rgn {
SteeringSectionResult followSteeringCorridor(const SteeringCorridorSection& section,
                                             SteeringGuideEpoch expected,
                                             Vec3 position,
                                             double lookAhead,
                                             WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    const auto status = steering_detail::validateGuideEpoch(
        section.epoch, section.revision, expected.steering, expected.guide);
    if (status != SteeringStatus::ready)
        return {status, {}};
    if (!std::isfinite(lookAhead) || lookAhead <= 0)
        return {SteeringStatus::invalidSettings, {}};
    if (!position.finite() || !section.target.finite())
        return {SteeringStatus::invalidInput, {}};
    if (section.bounds.classify(position) != PointRelation::inside
        || section.bounds.classify(section.target) != PointRelation::inside)
        return {SteeringStatus::incompatibleAxis, {}};
    // A single convex section and one target. O(1) work and scratch, with
    // neither a route scan nor allocations. The host checks the swept body.
    const auto offset = section.target - position;
    const auto distance = offset.length();
    if (!std::isfinite(distance))
        return {SteeringStatus::numericRange, {}};
    const auto target =
        distance <= lookAhead ? section.target : position + offset / distance * lookAhead;
    if (section.bounds.classify(target) != PointRelation::inside)
        return {SteeringStatus::numericRange, {}};
    return steering_detail::sectionArrival(position, target, distance > 0, expected);
}
} // namespace rgn
