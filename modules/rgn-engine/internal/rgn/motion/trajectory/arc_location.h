#pragma once
#include <rgn/motion/trajectory/navigation_trajectory_state.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <span>
namespace rgn::trajectory_detail {
struct SampleLocation {
    std::size_t segment;
    float parameter;
    float distance;
};
// A validated immutable curve supplies A ordered arc samples and at least one
// segment. Both read shapes use the same lower-bound ties, clamp and rounded
// interpolation. O(log A) comparisons, O(1) auxiliary storage, no allocation or
// world callbacks. This shares location work; it adds no sample approximation.
inline SampleLocation locateSample(std::span<const ArcSample> samples,
                                   std::size_t segmentCount,
                                   float length,
                                   float selectedDistance) noexcept {
    selectedDistance = std::clamp(selectedDistance, 0.0F, length);
    const auto upper = std::lower_bound(
        samples.begin(), samples.end(), selectedDistance, [](const ArcSample& sample, float value) {
            return sample.distance < value;
        });
    const std::size_t upperIndex = static_cast<std::size_t>(std::distance(samples.begin(), upper));
    const std::size_t selectedUpper = std::min(upperIndex, samples.size() - 1);
    const std::size_t lowerIndex = selectedUpper == 0 ? 0 : selectedUpper - 1;
    const ArcSample& lower = samples[lowerIndex];
    const ArcSample& higher = samples[selectedUpper];
    const float span = higher.distance - lower.distance;
    // A positive representable arc interval remains an interval at every scale.
    // Only equal cumulative distances have no interpolation denominator.
    const float blend = span > 0 ? (selectedDistance - lower.distance) / span : 0.0F;
    const std::size_t segmentIndex = std::min(higher.segment, segmentCount - 1);
    const float parameter = lower.segment == higher.segment
                                ? std::lerp(lower.parameter, higher.parameter, blend)
                                : higher.parameter * blend;
    return {segmentIndex, parameter, selectedDistance};
}
} // namespace rgn::trajectory_detail
