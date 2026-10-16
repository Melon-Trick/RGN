#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/arrival_region_controller.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>

#include <algorithm>
#include <cmath>
#include <optional>

namespace rgn::motion_detail {
bool supportsFixedGroundArrivalPlan(const MotionPlan& plan) {
    if (plan.segmentCount() != 1 || plan.departure(0) || !plan.constraint()
        || plan.constraint()->stamp().domain != navigation_domains::ground)
        return false;
    return std::ranges::all_of(plan.path().points,
                               [](const auto& point) { return !point.referenceFrame; });
}
std::optional<MovementController>
makeArrivalRegionController(const MotionPlan& plan,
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
} // namespace rgn::motion_detail
