#pragma once

#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/position_sampling.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace rgn::motion_detail {

// Continuously project inside the ordered search window, independently of arrival policy.
// Each sampled chord proposes at most one arc coordinate; the actual curve sample decides
// whether it improves the fit. No allocations or additional oracle queries are required.
// Read only validated positions through the trajectory's shared sampler contract;
// projection never consumes curvature or facing. With Q chord/refinement reads
// and A arc samples this remains O(Q log A) time and O(1) auxiliary storage, while
// omitting unreturned curvature work and full-frame copies. Query coordinates,
// ordering, ties and floating position arithmetic are unchanged; callbacks and
// physical certification retain their separate costs with the controller owner.
inline float projectTrajectory(const NavigationTrajectory& trajectory,
                               Vec3 position,
                               float start,
                               float end,
                               float step,
                               float fallback) {
    float closest = fallback;
    float squared = std::numeric_limits<float>::infinity();
    const auto consider = [&](Vec3 sample, float arc) {
        const float candidate = distanceSquared(position, sample);
        if (candidate < squared) {
            squared = candidate;
            closest = arc;
        }
    };
    std::optional<Vec3> previous;
    float previousArc = start;
    const auto count = static_cast<std::size_t>(std::ceil((end - start) / step));
    for (std::size_t index = 0; index <= count; ++index) {
        const float arc = std::min(end, start + static_cast<float>(index) * step);
        const auto sample = trajectory_detail::PositionSampling::sample(trajectory, arc);
        if (sample) {
            consider(*sample, arc);
            if (previous) {
                const Vec3 chord = *sample - *previous;
                const float lengthSquared = chord.lengthSquared();
                const float fraction =
                    lengthSquared > 0 ? dot(position - *previous, chord) / lengthSquared : 0;
                if (fraction > 0 && fraction < 1) {
                    const float refinedArc = std::lerp(previousArc, arc, fraction);
                    if (const auto refined =
                            trajectory_detail::PositionSampling::sample(trajectory, refinedArc))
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
