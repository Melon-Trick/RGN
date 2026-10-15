#include <rgn/engine/session/reservation_route_candidates.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>

#include <cmath>
#include <optional>

namespace rgn::engine_detail {
std::optional<MovementController>
makeReservationRouteController(const MotionPlan& plan,
                               const NavigationAgentProfile& agent,
                               const MovementControllerSettings& settings,
                               std::optional<float> arrivalPrecision) {
    if (!settings.valid()
        || (arrivalPrecision
            && (!std::isfinite(*arrivalPrecision) || *arrivalPrecision <= 0
                || *arrivalPrecision > settings.effectiveArrivalTolerance())))
        return std::nullopt;
    auto execution = settings;
    if (arrivalPrecision)
        execution.arrivalTolerance = *arrivalPrecision;
    MovementController controller(agent, execution);
    if (!controller.setMotionPlan(plan))
        return std::nullopt;
    return controller;
}
} // namespace rgn::engine_detail
