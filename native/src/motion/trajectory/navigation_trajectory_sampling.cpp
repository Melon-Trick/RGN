#include <rgn/motion/trajectory/navigation_trajectory_state.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <optional>
#include <utility>

#include "rgn/motion/trajectory/navigation_trajectory.h"
#include "rgn/navigation/foundation/navigation_types.h"

namespace rgn {
using namespace trajectory_detail;
std::optional<NavigationTrajectorySample>
NavigationTrajectory::sample(float selectedDistance) const noexcept {
    if (!valid() || !std::isfinite(selectedDistance))
        return std::nullopt;
    selectedDistance = std::clamp(selectedDistance, 0.0F, implementation_->length);
    const auto upper = std::lower_bound(
        implementation_->samples.begin(),
        implementation_->samples.end(),
        selectedDistance,
        [](const ArcSample& sample, float value) { return sample.distance < value; });
    const std::size_t upperIndex =
        static_cast<std::size_t>(std::distance(implementation_->samples.begin(), upper));
    const std::size_t selectedUpper = std::min(upperIndex, implementation_->samples.size() - 1);
    const std::size_t lowerIndex = selectedUpper == 0 ? 0 : selectedUpper - 1;
    const ArcSample& lower = implementation_->samples[lowerIndex];
    const ArcSample& higher = implementation_->samples[selectedUpper];
    const float span = higher.distance - lower.distance;
    const float blend =
        span > trajectoryEpsilon ? (selectedDistance - lower.distance) / span : 0.0F;
    const std::size_t segmentIndex = std::min(higher.segment, implementation_->segments.size() - 1);
    const float parameter = lower.segment == higher.segment
                                ? std::lerp(lower.parameter, higher.parameter, blend)
                                : higher.parameter * blend;
    return sampleSpanAtDistance(segmentIndex, parameter, selectedDistance);
}

std::optional<NavigationTrajectorySample>
NavigationTrajectory::sampleSpan(std::size_t segmentIndex, float parameter) const noexcept {
    if (!valid() || segmentIndex >= implementation_->segments.size() || !std::isfinite(parameter)
        || parameter < 0 || parameter > 1)
        return std::nullopt;
    const auto upper =
        std::lower_bound(implementation_->samples.begin(),
                         implementation_->samples.end(),
                         std::pair{segmentIndex, parameter},
                         [](const ArcSample& sample, const auto& target) {
                             return std::pair{sample.segment, sample.parameter} < target;
                         });
    const auto upperIndex =
        std::min(static_cast<std::size_t>(std::distance(implementation_->samples.begin(), upper)),
                 implementation_->samples.size() - 1);
    const auto& high = implementation_->samples[upperIndex];
    const auto& low = implementation_->samples[upperIndex ? upperIndex - 1 : 0];
    const float lowParameter = low.segment == segmentIndex ? low.parameter : 0;
    const float highParameter = high.segment == segmentIndex ? high.parameter : 1;
    const float blend = highParameter > lowParameter
                            ? (parameter - lowParameter) / (highParameter - lowParameter)
                            : 0;
    const float selectedDistance = std::lerp(low.distance, high.distance, blend);
    return sampleSpanAtDistance(segmentIndex, parameter, selectedDistance);
}
std::optional<NavigationTrajectorySample> NavigationTrajectory::sampleSpanAtDistance(
    std::size_t segmentIndex, float parameter, float selectedDistance) const noexcept {
    const CurveSegment& segment = implementation_->segments[segmentIndex];
    // One immutable span per synchronous sample. Keep the polynomial derivative
    // before tangent fallback/normalization; curvature uses its original magnitude.
    const Vec3 velocity = derivative(segment, parameter);
    Vec3 tangent = velocity;
    if (tangent.lengthSquared() <= trajectoryEpsilon)
        tangent = segment.end - segment.start;
    tangent = tangent.normalized();
    const Vec3 acceleration = secondDerivative(segment, parameter);
    const float speed = velocity.length();
    const float curvature = speed > trajectoryEpsilon
                                ? cross(velocity, acceleration).length() / (speed * speed * speed)
                                : 0.0F;
    NavigationTrajectorySample result{evaluate(segment, parameter),
                                      tangent,
                                      tangent,
                                      selectedDistance,
                                      implementation_->length > trajectoryEpsilon
                                          ? selectedDistance / implementation_->length
                                          : 0.0F,
                                      std::isfinite(curvature) ? curvature : 0.0F,
                                      segmentIndex};
    return result.valid() ? std::optional<NavigationTrajectorySample>{result} : std::nullopt;
}

std::optional<NavigationTrajectorySample>
NavigationTrajectory::sampleNormalized(float normalizedDistance) const noexcept {
    if (!valid() || !std::isfinite(normalizedDistance))
        return std::nullopt;
    return sample(std::clamp(normalizedDistance, 0.0F, 1.0F) * implementation_->length);
}

} // namespace rgn
