#pragma once

#include <rgn/motion/trajectory/navigation_trajectory.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace rgn::motion_detail {

// Continuously project inside the ordered search window, independently of arrival policy.
// Each sampled chord proposes at most one arc coordinate; the actual curve sample decides
// whether it improves the fit. No allocations or additional oracle queries are required.
inline float projectTrajectory(const NavigationTrajectory& trajectory,
                               Vec3 position,
                               float start,
                               float end,
                               float step,
                               float fallback) {
    float closest = fallback;
    float squared = std::numeric_limits<float>::infinity();
    const auto consider = [&](const NavigationTrajectorySample& sample, float arc) {
        const float candidate = distanceSquared(position, sample.position);
        if (candidate < squared) {
            squared = candidate;
            closest = arc;
        }
    };
    std::optional<NavigationTrajectorySample> previous;
    float previousArc = start;
    const auto count = static_cast<std::size_t>(std::ceil((end - start) / step));
    for (std::size_t index = 0; index <= count; ++index) {
        const float arc = std::min(end, start + static_cast<float>(index) * step);
        const auto sample = trajectory.sample(arc);
        if (sample) {
            consider(*sample, arc);
            if (previous) {
                const Vec3 chord = sample->position - previous->position;
                const float lengthSquared = chord.lengthSquared();
                const float fraction =
                    lengthSquared > 0 ? dot(position - previous->position, chord) / lengthSquared
                                      : 0;
                if (fraction > 0 && fraction < 1) {
                    const float refinedArc = std::lerp(previousArc, arc, fraction);
                    if (const auto refined = trajectory.sample(refinedArc))
                        consider(*refined, refinedArc);
                }
            }
        }
        previous = sample;
        previousArc = arc;
    }
    return closest;
}

} // namespace rgn::motion_detail
