#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/moving_formation_continuous.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/control/moving_formation_metric.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/control/moving_progress_execution.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>

namespace beyond_the_stars::moving_formation_detail {
namespace {
class ContinuousTiming {
    Work& work_;
    const ContinuousGeometry& geometry_;
    SharedBudgetVector<double> densities_;
    std::optional<LocalMetric> metric_;
    float cached_ = -1, geometricPhase_{};

public:
    ContinuousTiming(Work& work,
                     const ContinuousGeometry& geometry,
                     SharedBudgetVector<double> densities)
        : work_(work), geometry_(geometry), densities_(std::move(densities)) {}
    float begin(const NavigationAgentProfile&) {
        metric_.emplace(work_, densities_);
        cached_ = -1;
        geometricPhase_ = 0;
        return metric_->length(geometry_.length());
    }
    std::optional<Vec3> position(std::size_t member, float phase) {
        if (phase != cached_) {
            cached_ = phase;
            geometricPhase_ = metric_->phase(phase);
        }
        return geometry_.position(member, geometricPhase_);
    }
    void refine(NavigationAgentProfile&) {
        metric_.reset(); // End immutable borrowing before changing density.
        const auto span = std::min(
            static_cast<std::size_t>(geometricPhase_ * static_cast<float>(densities_.size() - 1)),
            densities_.size() - 2);
        densities_[span] /= double(work_.settings.retimingScale);
        densities_[span + 1] /= double(work_.settings.retimingScale);
    }
    const LocalMetric& metric() const {
        return *metric_;
    }
};
void publishFrameTimes(Work& work,
                       const ContinuousGeometry& geometry,
                       const LocalMetric& metric,
                       std::span<const NavigationTimedPoint> forecast) {
    const float end = forecast.back().position.x;
    std::size_t point = 1;
    for (std::size_t frame = 1; frame < work.result.frames.size(); ++frame) {
        work.check();
        const float phase = metric.frameParameter(frame);
        auto& output = work.result.frames[frame];
        output.frame = *geometry.frame(static_cast<float>(frame)
                                       / static_cast<float>(work.result.frames.size() - 1));
        output.seconds = forecast.back().seconds;
        for (; point < forecast.size(); ++point) {
            work.check();
            const float a = forecast[point - 1].position.x / end,
                        b = forecast[point].position.x / end;
            if (b >= phase && b > a) {
                output.seconds = std::lerp(forecast[point - 1].seconds,
                                           forecast[point].seconds,
                                           static_cast<double>((phase - a) / (b - a)));
                break;
            }
        }
    }
}
} // namespace
void executeContinuous(Work& work,
                       std::span<const NavigationTransform> guide,
                       std::span<const SharedBudgetVector<Vec3>> targets) {
    auto& result = work.result;
    const auto& settings = work.settings;

    executeAssembly(work, guide.front(), targets.front());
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
    auto deformations = prepareDeformations(work, guide, targets, &*built.trajectory);
    moving_formation_detail::ContinuousGeometry geometry(
        guide, targets, std::move(*built.trajectory), deformations);
    if (!geometry.valid())
        work.fail(PathStatus::invalidRequest, Reason::unsupportedCapability);
    auto densities = work.storage<double>(guide.size());
    std::fill(densities.begin(), densities.end(), 1.);
    const double unit = double(geometry.length()) / double(guide.size() - 1);
    if (!std::isfinite(unit) || unit <= 0)
        work.fail(PathStatus::noPath, Reason::dynamics);
    for (std::size_t span = 0; span < deformations.size(); ++span) {
        work.check();
        if (deformations[span].progress.empty())
            continue;
        const double density = 1 + 1.875 * deformations[span].progress.back() / unit;
        if (!std::isfinite(density))
            work.fail(PathStatus::noPath, Reason::dynamics);
        densities[span] = std::max(densities[span], density);
        densities[span + 1] = std::max(densities[span + 1], density);
    }
    ContinuousTiming timing(work, geometry, std::move(densities));
    const auto forecast = executeRetimed(work, timing);
    publishFrameTimes(work, geometry, timing.metric(), forecast);
    restoreTerminal(work, guide.back());
}
} // namespace beyond_the_stars::moving_formation_detail
