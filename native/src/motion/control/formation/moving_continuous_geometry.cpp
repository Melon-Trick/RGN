#include <beyond_the_stars/motion/control/formation_transition.h>
#include <beyond_the_stars/motion/control/moving_formation_continuous.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>

namespace beyond_the_stars::moving_formation_detail {
namespace {
NavigationTransform
orientation(const NavigationTransform& from, const NavigationTransform& to, float phase) noexcept {
    if (phase == 0)
        return from;
    if (phase == 1)
        return to;
    const auto a = from.forward.normalized(), b = to.forward.normalized();
    const auto c = from.right(), d = to.right();
    const auto e = from.up.normalized(), f = to.up.normalized();
    auto axis = cross(a, b) + cross(c, d) + cross(e, f);
    const float sine = .5F * axis.length();
    const float cosine = std::clamp(.5F * (dot(a, b) + dot(c, d) + dot(e, f) - 1.F), -1.F, 1.F);
    const float angle = std::atan2(sine, cosine);
    if (sine == 0 && cosine < 0) {
        // A half-turn has a zero skew part. At least one basis sum projects onto its axis.
        axis = a + b;
        if ((c + d).lengthSquared() > axis.lengthSquared())
            axis = c + d;
        if ((e + f).lengthSquared() > axis.lengthSquared())
            axis = e + f;
    }
    return from.integrated({}, axis.normalized(0) * angle, phase);
}
std::pair<std::size_t, float> spanAt(std::size_t count, float phase) noexcept {
    const float parameter = phase * static_cast<float>(count);
    const auto span = std::min(static_cast<std::size_t>(parameter), count - 1);
    return {span, parameter - static_cast<float>(span)};
}
} // namespace
ContinuousGeometry::ContinuousGeometry(std::span<const NavigationTransform> guide,
                                       std::span<const Targets> targets,
                                       NavigationTrajectory centre,
                                       std::span<const DeformationSpan> deformations) noexcept
    : guide_(guide), targets_(targets), centre_(std::move(centre)), deformations_(deformations) {}
bool ContinuousGeometry::valid() const noexcept {
    return guide_.size() >= 2 && targets_.size() == guide_.size() && centre_.valid()
           && centre_.segmentCount() + 1 == guide_.size()
           && deformations_.size() + 1 == guide_.size();
}
float ContinuousGeometry::length() const noexcept {
    return centre_.length();
}
std::optional<NavigationTransform> ContinuousGeometry::frame(float phase) const noexcept {
    if (!valid() || !std::isfinite(phase) || phase < 0 || phase > 1)
        return std::nullopt;
    const auto [span, local] = spanAt(guide_.size() - 1, phase);
    const auto centre = centre_.sampleSpan(span, local);
    if (!centre)
        return std::nullopt;
    auto result = orientation(guide_[span], guide_[span + 1], formationTransition(local));
    result.translation = centre->position;
    return result.valid() ? std::optional{result} : std::nullopt;
}
std::optional<Vec3> ContinuousGeometry::position(std::size_t member, float phase) const noexcept {
    const auto [span, local] = spanAt(guide_.size() - 1, phase);
    const auto& fixed = deformations_[span].targetFrame;
    const auto transform = frame(phase);
    if (!transform)
        return std::nullopt;
    if (member >= targets_[span].size() || member >= targets_[span + 1].size())
        return std::nullopt;
    const auto from = guide_[span].inverseTransformPoint(targets_[span][member]);
    const auto to =
        (fixed ? *fixed : guide_[span + 1]).inverseTransformPoint(targets_[span + 1][member]);
    const auto result = mapDeformation(from,
                                       to,
                                       deformations_[span],
                                       member,
                                       local,
                                       *transform,
                                       guide_[span + 1].translation - guide_[span].translation);
    return result.finite() ? std::optional{result} : std::nullopt;
}
} // namespace beyond_the_stars::moving_formation_detail
