#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/schedule/driven_rollout.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <optional>
#include <utility>
#include <vector>

namespace rgn {
namespace {
// Convert the service's admitted physical frame to the existing rollout contract.
// This is lifecycle classification, never an inference of certificate provenance.
motion_detail::DrivenScheduleFrame classifyDrivenFrame(const NavigationServiceOutput& frame,
                                                       bool braking) {
    const bool interrupted = braking && frame.state == NavigationServiceState::cancelled
                             && frame.driven
                             && frame.driven->status == NavigationDrivenStatus::parked;
    if (!frame.driven || !frame.movement.valid || frame.state == NavigationServiceState::failed
        || (frame.state == NavigationServiceState::cancelled && !interrupted))
        return {{},
                false,
                frame.pathStatus == PathStatus::success ? PathStatus::noPath : frame.pathStatus};
    const bool complete = interrupted || frame.state == NavigationServiceState::succeeded
                          || (braking && frame.state == NavigationServiceState::followingPath
                              && frame.driven->status == NavigationDrivenStatus::parked);
    return {*frame.driven, complete};
}
} // namespace
NavigationDrivenSchedule NavigationService::Implementation::forecastDrivenPlayback(
    const NavigationService& source,
    NavigationAgentHandle handle,
    const NavigationDrivenForecast& initial,
    const NavigationMotionScheduleSettings& settings,
    std::vector<TrajectoryConstraintStamp>* stamps,
    const QueryControl& execution) {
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
    auto* agent = copy->implementation_->resolve(handle);
    if (!agent)
        return {};
    agent->controller.braking(settings.braking);
    auto forecast = initial;
    std::vector<TrajectoryConstraintStamp> provenance;
    auto result = motion_detail::rolloutDriven(
        initial.observed,
        settings,
        [&](const auto& state) {
            // Preserve refusal before model/action callbacks when the active
            // segment has no certificate. The actual step owner supplies the
            // resulting stamp below; this preflight does not infer its origin.
            const auto leaf =
                stamps ? plan->segment(copy->status(handle).segmentIndex) : std::nullopt;
            if (stamps && (!leaf || !leaf->constraintStamp()))
                return motion_detail::DrivenScheduleFrame{};
            std::optional<TrajectoryConstraintStamp> stamp;
            forecast.observed = state;
            const auto frame =
                copy->driveImpl(handle, forecast, settings.timeStep, stamps ? &stamp : nullptr);
            const auto classified = classifyDrivenFrame(frame, settings.braking);
            if (!classified.movement.movement.valid)
                return classified;
            if (stamps) {
                if (!stamp)
                    return motion_detail::DrivenScheduleFrame{};
                provenance.push_back(*stamp);
            }
            return classified;
        },
        execution);
    if (stamps && result.schedule.status == PathStatus::success) {
        if (settings.goalHoldSeconds > 0)
            provenance.push_back(provenance.back());
        *stamps = std::move(provenance);
    }
    return result;
}
} // namespace rgn
