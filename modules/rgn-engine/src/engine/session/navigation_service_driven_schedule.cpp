#include <rgn/engine/session/execution/driven_step_access.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/schedule/driven_rollout.h>
#include <rgn/motion/trajectory/motion_plan.h>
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
// One synchronous step producer: validate the retained source before callbacks,
// execute through the existing service owner, then append only the certificate
// of an applicable proposal. The rollout owns cumulative work and publication.
motion_detail::DrivenScheduleFrame
preparePlaybackFrame(NavigationService& service,
                     NavigationAgentHandle handle,
                     const NavigationDrivenForecast& forecast,
                     const MotionPlan& plan,
                     float deltaTime,
                     bool braking,
                     std::vector<TrajectoryConstraintStamp>* provenance) {
    const auto leaf = provenance ? plan.segment(service.status(handle).segmentIndex) : std::nullopt;
    if (provenance && (!leaf || !leaf->constraintStamp()))
        return {};
    std::optional<engine_detail::DrivenStepReceipt> receipt;
    const auto frame =
        provenance
            ? engine_detail::DrivenStepAccess::drive(service, handle, forecast, deltaTime, receipt)
            : service.drive(handle, forecast, deltaTime);
    const auto classified = classifyDrivenFrame(frame, braking);
    if (!classified.movement.movement.valid)
        return classified;
    if (provenance) {
        if (!receipt || !receipt->constraint)
            return {};
        provenance->push_back(*receipt->constraint);
    }
    return classified;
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
            forecast.observed = state;
            return preparePlaybackFrame(*copy,
                                        handle,
                                        forecast,
                                        *plan,
                                        settings.timeStep,
                                        settings.braking,
                                        stamps ? &provenance : nullptr);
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
