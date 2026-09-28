#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/control/driven_schedule_rollout.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars {
NavigationDrivenSchedule NavigationService::Implementation::forecastDrivenPlayback(
    const NavigationService& source,
    NavigationAgentHandle handle,
    const NavigationDrivenForecast& initial,
    const NavigationMotionScheduleSettings& settings,
    std::vector<TrajectoryConstraintStamp>* stamps) {
    if (stamps)
        stamps->clear();
    if (!initial.valid() || !settings.valid() || !initial.settings.parkingEnabled)
        return {};
    auto copy = source.snapshotPlayback(handle);
    if (!copy)
        return {};
    const auto plan = copy->motionPlan(handle);
    if (!plan)
        return {};
    copy->implementation_->resolve(handle)->controller.braking(settings.braking);
    auto forecast = initial;
    std::vector<TrajectoryConstraintStamp> provenance;
    auto result = motion_detail::rolloutDriven(initial.observed, settings, [&](const auto& state) {
        const auto leaf = stamps ? plan->segment(copy->status(handle).segmentIndex) : std::nullopt;
        const auto stamp = leaf ? leaf->constraintStamp() : std::nullopt;
        if (stamps && !stamp)
            return motion_detail::DrivenScheduleFrame{};
        forecast.observed = state;
        const auto frame = copy->drive(handle, forecast, settings.timeStep);
        if (!frame.driven || !frame.movement.valid || frame.state == NavigationServiceState::failed
            || frame.state == NavigationServiceState::cancelled)
            return motion_detail::DrivenScheduleFrame{
                {},
                false,
                frame.pathStatus == PathStatus::success ? PathStatus::noPath : frame.pathStatus};
        if (stamps)
            provenance.push_back(*stamp);
        const bool complete =
            frame.state == NavigationServiceState::succeeded
            || (settings.braking && frame.state == NavigationServiceState::followingPath
                && frame.driven->status == NavigationDrivenStatus::parked);
        return motion_detail::DrivenScheduleFrame{*frame.driven, complete};
    });
    if (stamps && result.schedule.status == PathStatus::success) {
        if (settings.goalHoldSeconds > 0)
            provenance.push_back(provenance.back());
        *stamps = std::move(provenance);
    }
    return result;
}
} // namespace beyond_the_stars
