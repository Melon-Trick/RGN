#include <rgn/motion/trajectory/navigation_trajectory_state.h>
#include <rgn/motion/trajectory/position_sampling.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>

#include "rgn/motion/trajectory/navigation_trajectory.h"
#include "rgn/navigation/foundation/navigation_types.h"

namespace rgn {
using namespace trajectory_detail;
namespace {
struct SampleLocation {
    std::size_t segment;
    float parameter;
    float distance;
};
// A validated immutable curve supplies A ordered arc samples and at least one
// segment. Both read shapes use the same lower-bound ties, clamp and rounded
// interpolation. O(log A) comparisons, O(1) auxiliary storage, no allocation or
// world callbacks. This shares location work; it adds no sample approximation.
SampleLocation locateSample(std::span<const ArcSample> samples,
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
// Pure differential normalization, O(1) time/auxiliary storage, no allocation or
// callbacks. Preserve ordinary float arithmetic; only a subnormal/overflowed
// squared norm uses double hypot, whose exponent range covers finite float
// components without squared-norm underflow. No geometric tolerance discards a
// nonzero derivative. This repairs numerical range, not an asymptotic speedup;
// fitting/certification, allocation and destruction costs are outside sampling.
Vec3 sampleDirection(Vec3 value) noexcept {
    const float squared = value.lengthSquared();
    if (std::isnormal(squared))
        return value / std::sqrt(squared);
    if (!value.finite())
        return value;
    const double magnitude = std::hypot(double(value.x), double(value.y), double(value.z));
    if (magnitude == 0)
        return {};
    return {static_cast<float>(double(value.x) / magnitude),
            static_cast<float>(double(value.y) / magnitude),
            static_cast<float>(double(value.z) / magnitude)};
}
float sampleCurvature(Vec3 velocity, Vec3 acceleration) noexcept {
    const float speed = velocity.length();
    // Retain the ordinary arithmetic path. The old cutoff now selects a numeric
    // implementation only: a smaller nonzero derivative still has curvature.
    if (speed > trajectoryEpsilon)
        return cross(velocity, acceleration).length() / (speed * speed * speed);
    const double magnitude = std::hypot(double(velocity.x), double(velocity.y), double(velocity.z));
    if (magnitude == 0)
        return 0;
    const double x =
        double(velocity.y) * double(acceleration.z) - double(velocity.z) * double(acceleration.y);
    const double y =
        double(velocity.z) * double(acceleration.x) - double(velocity.x) * double(acceleration.z);
    const double z =
        double(velocity.x) * double(acceleration.y) - double(velocity.y) * double(acceleration.x);
    return static_cast<float>(std::hypot(x, y, z) / (magnitude * magnitude * magnitude));
}
// The compile-time choice controls returned fields, not the fitted algorithm.
// Both reads share derivative fallback, tangent normalization and the full sample
// validity predicate. Full curvature is a nonnegative length divided by a positive
// speed cube, or zero; nonfinite results are sanitized to zero. Substituting zero
// for this unreturned field therefore preserves position-read presence exactly.
// O(1) time/storage per frame; position reads omit acceleration/cross/speed work
// and never expose a fabricated curvature. Full reads keep their arithmetic order.
// No retained cache, allocation, world callback or floating-mode change is added.
template <bool WithCurvature>
std::optional<std::conditional_t<WithCurvature, NavigationTrajectorySample, Vec3>>
sampleFrame(const CurveSegment& segment,
            float parameter,
            float selectedDistance,
            float length,
            std::size_t segmentIndex) noexcept {
    // One immutable span per synchronous sample. Keep the polynomial derivative
    // before tangent fallback/normalization; curvature uses its original magnitude.
    const Vec3 velocity = derivative(segment, parameter);
    Vec3 tangent = sampleDirection(velocity);
    if (tangent == Vec3{})
        tangent = sampleDirection(segment.end - segment.start);
    float curvature{};
    if constexpr (WithCurvature) {
        const Vec3 acceleration = secondDerivative(segment, parameter);
        curvature = sampleCurvature(velocity, acceleration);
    }
    NavigationTrajectorySample result{evaluate(segment, parameter),
                                      tangent,
                                      tangent,
                                      selectedDistance,
                                      length > 0 ? selectedDistance / length : 0.0F,
                                      std::isfinite(curvature) ? curvature : 0.0F,
                                      segmentIndex};
    if (!result.valid())
        return std::nullopt;
    if constexpr (WithCurvature)
        return result;
    else
        return result.position;
}
} // namespace
std::optional<NavigationTrajectorySample>
NavigationTrajectory::sample(float selectedDistance) const noexcept {
    if (!valid() || !std::isfinite(selectedDistance))
        return std::nullopt;
    const auto at = locateSample(implementation_->samples,
                                 implementation_->segments.size(),
                                 implementation_->length,
                                 selectedDistance);
    return sampleSpanAtDistance(at.segment, at.parameter, at.distance);
}
std::optional<Vec3>
trajectory_detail::PositionSampling::sample(const NavigationTrajectory& trajectory,
                                            float selectedDistance) noexcept {
    if (!trajectory.valid() || !std::isfinite(selectedDistance))
        return std::nullopt;
    const auto& storage = *trajectory.implementation_;
    const auto at =
        locateSample(storage.samples, storage.segments.size(), storage.length, selectedDistance);
    return sampleFrame<false>(
        storage.segments[at.segment], at.parameter, at.distance, storage.length, at.segment);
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
    return sampleFrame<true>(implementation_->segments[segmentIndex],
                             parameter,
                             selectedDistance,
                             implementation_->length,
                             segmentIndex);
}

std::optional<NavigationTrajectorySample>
NavigationTrajectory::sampleNormalized(float normalizedDistance) const noexcept {
    if (!valid() || !std::isfinite(normalizedDistance))
        return std::nullopt;
    return sample(std::clamp(normalizedDistance, 0.0F, 1.0F) * implementation_->length);
}

} // namespace rgn
