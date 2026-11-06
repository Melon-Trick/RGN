// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include "../detail/steering_snapshot.h"
#include "../detail/vector_mean.h"
#include <cmath>

namespace rgn {
SteeringTrailResult resolveSteeringTrail(const SteeringTrailObservation& trail,
                                         SteeringEpoch expected,
                                         const SteeringTrailSettings& settings,
                                         WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    const auto positive = [](double value) { return std::isfinite(value) && value > 0; };
    if (!positive(settings.distanceBehind) || !positive(settings.maximumAge)
        || !positive(settings.maximumSegmentLength) || settings.maximumSamples < 2)
        return {SteeringStatus::invalidSettings, {}};
    if (!steering_detail::validSteeringEpoch(expected)
        || !steering_detail::validSteeringRevision(trail.frame)
        || !steering_detail::validSteeringRevision(trail.revision)
        || !std::isfinite(trail.advanceSpeed) || trail.advanceSpeed < 0)
        return {SteeringStatus::invalidInput, {}};
    if (trail.frame != expected.frame)
        return {SteeringStatus::incompatibleFrame, {}};
    const auto samples = trail.samples;
    if (samples.size() > settings.maximumSamples)
        return {SteeringStatus::trailSampleLimit, {}};
    if (samples.size() < 2)
        return {SteeringStatus::insufficientTrail, {}};
    if (!work.consume(samples.size()))
        return {SteeringStatus::workLimit, {}};
    const auto& newest = samples.back();
    if (!std::isfinite(newest.time) || !newest.position.finite())
        return {SteeringStatus::invalidInput, {}};
    if (newest.time != expected.time)
        return {SteeringStatus::staleTarget, {}};

    std::optional<Vec3> point;
    Vec3 velocity{};
    double remaining = settings.distanceBehind;
    // For N borrowed samples, one reverse scan is O(N) time and O(1) local
    // memory. Precharge one credit per sample and validate the entire window,
    // even after selecting a segment. Subtract lengths rather than building
    // an arc-length table or summing a potentially overflowing total. No
    // allocation or retained trace. Host sampling and admission are separate.
    for (auto index = samples.size() - 1; index > 0; --index) {
        const auto& recent = samples[index];
        const auto& older = samples[index - 1];
        if (!std::isfinite(older.time) || older.time >= recent.time || !older.position.finite())
            return {SteeringStatus::invalidInput, {}};
        const auto delta = recent.position - older.position;
        const auto length = delta.length();
        if (!std::isfinite(length))
            return {SteeringStatus::numericRange, {}};
        if (length > settings.maximumSegmentLength)
            return {SteeringStatus::discontinuousTrail, {}};
        if (point || length == 0)
            continue;
        if (remaining > length) {
            remaining -= length;
            continue;
        }
        point = steering_detail::interpolate(recent.position, older.position, remaining / length);
        // The finite nonzero segment has a unit direction. Scaling inside
        // unit() keeps its rate accurate even when length is subnormal.
        velocity = *delta.unit() * trail.advanceSpeed;
    }
    const auto age = newest.time - samples.front().time;
    if (!std::isfinite(age) || !velocity.finite())
        return {SteeringStatus::numericRange, {}};
    if (age > settings.maximumAge)
        return {SteeringStatus::staleTarget, {}};
    if (!point)
        return {SteeringStatus::insufficientTrail, {}};
    return {
        SteeringStatus::ready,
        SteeringTargetObservation{*point,
                                  SteeringTargetMotion{velocity,
                                                       expected.frame,
                                                       trail.revision,
                                                       expected.time,
                                                       expected.time,
                                                       SteeringTargetTimeModel::instantaneous}}};
}
} // namespace rgn
