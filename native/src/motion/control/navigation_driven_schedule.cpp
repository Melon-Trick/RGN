#include <rgn/motion/control/driven_schedule_rollout.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/models/navigation_motion_model.h>

#include <cstddef>
#include <utility>

namespace rgn {
NavigationDrivenSchedule buildDrivenSchedule(const MovementController& controller,
                                             const INavigationMotionModel& model,
                                             const NavigationDrivenSettings& dynamics,
                                             const NavigationDrivenState& observed,
                                             const NavigationMotionScheduleSettings& settings) {
    return buildDrivenSchedule(controller, model, dynamics, observed, settings, {});
}
NavigationDrivenSchedule buildDrivenSchedule(const MovementController& controller,
                                             const INavigationMotionModel& model,
                                             const NavigationDrivenSettings& dynamics,
                                             const NavigationDrivenState& observed,
                                             const NavigationMotionScheduleSettings& settings,
                                             const QueryControl& execution) {
    NavigationDrivenSchedule result;
    if (!settings.valid() || !dynamics.valid() || !dynamics.parkingEnabled || !observed.valid()
        || !model.valid())
        return result;
    auto snapshot = snapshotMotionController(controller);
    if (!snapshot)
        return result;
    snapshot->braking(settings.braking);
    return motion_detail::rolloutDriven(
        observed,
        settings,
        [&](const auto& state) {
            auto next = driveMovement(*snapshot, model, dynamics, state, settings.timeStep);
            const bool complete = next.status == NavigationDrivenStatus::parked;
            return motion_detail::DrivenScheduleFrame{std::move(next), complete};
        },
        execution);
}
} // namespace rgn
