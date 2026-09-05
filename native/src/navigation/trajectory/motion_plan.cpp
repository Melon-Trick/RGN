#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/trajectory/ground_trajectory_constraint.h>
#include <beyond_the_stars/navigation/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/trajectory/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars {

struct MotionPlan::Implementation {
    Path discrete;
    std::optional<NavigationTrajectory> curve;
    std::shared_ptr<const GroundTrajectoryConstraint> constraint;
    MotionPlanStatus status{MotionPlanStatus::invalid};
    std::optional<NavigationTrajectoryBuildStatus> fittingStatus;
    std::optional<TrajectoryConstraintStamp> constraintStamp;
};

bool MotionPlanSettings::valid() const noexcept {
    return fitting.valid() && maximumSteeringRefinements > 0
           && std::isfinite(maximumSurfaceDeviation) && maximumSurfaceDeviation >= 0.0F
           && maximumCorridorTriangles > 0;
}

MotionPlan MotionPlan::buildGround(Path path,
                                   float agentRadius,
                                   float agentHeight,
                                   const MotionPlanSettings& settings) {
    MotionPlan result;
    if (path.empty() || !settings.valid() || !std::isfinite(agentRadius) || agentRadius < 0.0F
        || !std::isfinite(agentHeight) || agentHeight < 0.0F
        || std::ranges::any_of(
            path.points, [](const auto& point) { return !point.position.finite(); }))
        return result;
    auto data = std::make_shared<Implementation>();
    data->discrete = std::move(path);
    data->status = MotionPlanStatus::missingCorridor;
    result.implementation_ = data;
    const Path& source = data->discrete;
    if (source.points.size() < 2 || source.topology.size() != 1)
        return result;
    const auto& span = source.topology.front();
    if (!span.snapshot || span.firstPathPoint != 0 || span.lastPathPoint != source.points.size() - 1
        || span.snapshot->domain != navigation_domains::ground)
        return result;
    if (!source.referenceFrameRevisions.empty()
        || std::ranges::any_of(source.points,
                               [](const auto& point) { return point.referenceFrame != 0; })) {
        data->status = MotionPlanStatus::invalidCorridor;
        return result;
    }
    if (!source.portalTraversals.empty()
        || std::ranges::any_of(span.snapshot->cells,
                               [](const auto& cell) { return cell.transition; })) {
        data->status = MotionPlanStatus::requiresActionSplit;
        return result;
    }
    if (span.snapshot->bakedAgentHeight <= 0.0F || agentRadius > span.snapshot->bakedAgentRadius
        || agentHeight > span.snapshot->bakedAgentHeight) {
        data->status = MotionPlanStatus::incompatibleBody;
        return result;
    }
    auto constraint = std::make_shared<GroundTrajectoryConstraint>(
        span.snapshot, settings.maximumSurfaceDeviation, settings.maximumCorridorTriangles);
    if (!constraint->valid()) {
        data->status = MotionPlanStatus::invalidCorridor;
        return result;
    }
    // Body clearance/headroom was already baked. fitting.agentRadius is EXTRA inset for
    // the center curve, not a second erosion by the physical body radius.
    data->constraintStamp = constraint->stamp();
    auto built = NavigationTrajectory::build(source, *constraint, settings.fitting);
    data->fittingStatus = built.status;
    if (!built || !built.trajectory->valid()) {
        if (built.status == NavigationTrajectoryBuildStatus::success)
            data->fittingStatus = NavigationTrajectoryBuildStatus::invalidPath;
        data->status = MotionPlanStatus::fittingFailed;
        return result;
    }
    data->curve = std::move(built.trajectory);
    data->constraint = std::move(constraint);
    data->status = MotionPlanStatus::certifiedGround;
    // The curve already owns an exact copy, including every revision and topology span.
    data->discrete = {};
    return result;
}

MotionPlanStatus MotionPlan::status() const noexcept {
    return implementation_ ? implementation_->status : MotionPlanStatus::invalid;
}

const Path& MotionPlan::path() const noexcept {
    static const Path empty;
    if (!implementation_)
        return empty;
    return implementation_->curve ? implementation_->curve->sourcePath()
                                  : implementation_->discrete;
}

const NavigationTrajectory* MotionPlan::trajectory() const noexcept {
    return implementation_ && implementation_->curve ? &*implementation_->curve : nullptr;
}

const TrajectoryConstraint* MotionPlan::constraint() const noexcept {
    return implementation_ ? implementation_->constraint.get() : nullptr;
}

std::optional<NavigationTrajectoryBuildStatus> MotionPlan::fittingStatus() const noexcept {
    return implementation_ ? implementation_->fittingStatus : std::nullopt;
}

std::optional<TrajectoryConstraintStamp> MotionPlan::constraintStamp() const noexcept {
    return implementation_ ? implementation_->constraintStamp : std::nullopt;
}

} // namespace beyond_the_stars
