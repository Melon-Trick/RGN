#include <beyond_the_stars/motion/control/moving_formation_continuous.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <utility>

#include "beyond_the_stars/motion/agent/agent_profile.h"
#include "beyond_the_stars/motion/trajectory/navigation_trajectory.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"

namespace beyond_the_stars::moving_formation_detail {
namespace {
// C2 endpoint blend for frame/shape transitions. This is a state interpolation, not a curve
// fitting alternative: all centre geometry is evaluated by NavigationTrajectory.
float transition(float phase) noexcept {
    return phase * phase * phase * (10.F + phase * (-15.F + 6.F * phase));
}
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
                                       NavigationTrajectory centre) noexcept
    : guide_(guide), targets_(targets), centre_(std::move(centre)) {}
bool ContinuousGeometry::valid() const noexcept {
    return guide_.size() >= 2 && targets_.size() == guide_.size() && centre_.valid()
           && centre_.segmentCount() + 1 == guide_.size();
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
    auto result = orientation(guide_[span], guide_[span + 1], transition(local));
    result.translation = centre->position;
    return result.valid() ? std::optional{result} : std::nullopt;
}
std::optional<Vec3> ContinuousGeometry::position(std::size_t member, float phase) const noexcept {
    const auto transform = frame(phase);
    if (!transform)
        return std::nullopt;
    const auto [span, local] = spanAt(guide_.size() - 1, phase);
    if (member >= targets_[span].size() || member >= targets_[span + 1].size())
        return std::nullopt;
    const auto from = guide_[span].inverseTransformPoint(targets_[span][member]);
    const auto to = guide_[span + 1].inverseTransformPoint(targets_[span + 1][member]);
    const auto result = transform->transformPoint(from + (to - from) * transition(local));
    return result.finite() ? std::optional{result} : std::nullopt;
}
void executeContinuous(Work& work,
                       std::span<const NavigationTransform> guide,
                       std::span<const SharedBudgetVector<Vec3>> targets) {
    auto& result = work.result;
    const auto& settings = work.settings;
    const auto agents = work.agents;

    work.leg(targets.front());
    result.frames.front().seconds = result.tracks.front().points.back().seconds;
    if (guide.size() < 2)
        return;
    class Support final : public TrajectoryConstraint {
    public:
        explicit Support(Work& work) : work_(work) {}
        TrajectoryConstraintStamp stamp() const override {
            return work_.agents.front().terrain->stamp();
        }
        bool contains(Vec3 point) const override {
            return permitsSegment(point, point, 0);
        }
        bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
            for (std::size_t member = 0; member < work_.agents.size(); ++member)
                if (!work_.permits(member, from, to, radius))
                    return false;
            return true;
        }

    private:
        Work& work_;
    } support(work);
    auto pathLease = work.scratch(guide.size(), sizeof(PathPoint));
    Path path;
    path.points.reserve(guide.size());
    for (const auto& frame : guide)
        path.points.push_back({frame.translation});
    auto fitting = settings.fitting;
    auto built = NavigationTrajectory::build(
        path, support, fitting, settings.smoothing, work.execution.memoryBudget);
    if (!built)
        work.fail(built.status == NavigationTrajectoryBuildStatus::sampleBudgetExceeded
                      ? PathStatus::budgetExceeded
                      : PathStatus::noPath,
                  Reason::terrain);
    moving_formation_detail::ContinuousGeometry geometry(
        guide, targets, std::move(*built.trajectory));
    if (!geometry.valid())
        work.fail(PathStatus::invalidRequest, Reason::unsupportedCapability);
    NavigationAgentProfile driver;
    driver.domains = {navigation_domains::volume};
    driver.radius = 0;
    driver.maximumSpeed = driver.maximumAcceleration = driver.maximumDeceleration =
        driver.maximumJerk = std::numeric_limits<float>::max();
    for (const auto& agent : agents) {
        driver.maximumSpeed = std::min(driver.maximumSpeed, .9F * agent.profile.maximumSpeed);
        driver.maximumAcceleration =
            std::min(driver.maximumAcceleration, .9F * agent.profile.maximumAcceleration);
        driver.maximumDeceleration =
            std::min(driver.maximumDeceleration, .9F * agent.profile.maximumDeceleration);
        driver.maximumJerk = std::min(driver.maximumJerk, .9F * agent.profile.maximumJerk);
    }
    for (std::size_t attempt = 0; attempt < settings.maximumRetimingPasses; ++attempt) {
        work.check();
        auto forecast = work.storage<NavigationTimedPoint>();
        const auto prediction = work.progress(geometry.length(), driver, forecast);
        const float end = prediction.terminal.position.x;
        if (end <= 0 || forecast.size() < 2)
            work.fail(PathStatus::noPath, Reason::dynamics);
        if (work.append(forecast, end, [&](std::size_t member, float phase) {
                return geometry.position(member, phase);
            })) {
            ++result.legs;
            for (std::size_t frame = 1; frame < guide.size(); ++frame) {
                const float phase =
                    static_cast<float>(frame) / static_cast<float>(guide.size() - 1);
                auto& output = result.frames[frame];
                output.frame = *geometry.frame(phase);
                output.seconds = forecast.back().seconds;
                for (std::size_t point = 1; point < forecast.size(); ++point) {
                    const float a = forecast[point - 1].position.x / end;
                    const float b = forecast[point].position.x / end;
                    if (b >= phase && b > a) {
                        output.seconds = std::lerp(forecast[point - 1].seconds,
                                                   forecast[point].seconds,
                                                   static_cast<double>((phase - a) / (b - a)));
                        break;
                    }
                }
            }
            return;
        }
        driver.maximumSpeed *= settings.retimingScale;
        driver.maximumAcceleration *= settings.retimingScale;
        driver.maximumDeceleration *= settings.retimingScale;
        driver.maximumJerk *= settings.retimingScale;
    }
    work.fail(PathStatus::noPath, Reason::dynamics);
}
} // namespace beyond_the_stars::moving_formation_detail
