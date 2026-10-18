#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace rgn::motion_detail {
bool supportsFixedGroundArrivalPlan(const MotionPlan& plan) {
    if (plan.segmentCount() != 1 || plan.departure(0) || !plan.constraint()
        || plan.constraint()->stamp().domain != navigation_domains::ground)
        return false;
    return std::ranges::all_of(plan.path().points,
                               [](const auto& point) { return !point.referenceFrame; });
}
namespace {
std::optional<MovementControllerSettings>
arrivalExecutionSettings(const MovementControllerSettings& settings,
                         std::optional<float> arrivalPrecision) {
    if (!settings.valid()
        || (arrivalPrecision
            && (!std::isfinite(*arrivalPrecision) || *arrivalPrecision <= 0
                || *arrivalPrecision > settings.effectiveArrivalTolerance())))
        return std::nullopt;
    auto execution = settings;
    if (arrivalPrecision)
        execution.arrivalTolerance = *arrivalPrecision;
    return execution;
}
std::optional<MovementController> install(const MotionPlan& plan,
                                          NavigationAgentProfile&& agent,
                                          const MovementControllerSettings& execution) {
    MovementController controller(std::move(agent), execution);
    if (!controller.setMotionPlan(plan))
        return std::nullopt;
    return controller;
}
} // namespace
std::optional<MovementController>
makeArrivalRegionController(const MotionPlan& plan,
                            const NavigationAgentProfile& agent,
                            const MovementControllerSettings& settings,
                            std::optional<float> arrivalPrecision) {
    const auto execution = arrivalExecutionSettings(settings, arrivalPrecision);
    return execution ? install(plan, NavigationAgentProfile(agent), *execution) : std::nullopt;
}
std::optional<MovementController>
makeArrivalRegionController(const MotionPlan& plan,
                            NavigationAgentProfile&& agent,
                            const MovementControllerSettings& settings,
                            std::optional<float> arrivalPrecision) {
    const auto execution = arrivalExecutionSettings(settings, arrivalPrecision);
    // I identifier values: the existing borrowed entry still copies in O(I) time/storage.
    // This ownership-transfer entry moves vector owners in O(1) added work/storage after
    // the caller's admitted O(I) snapshot, avoiding a second O(I) copy and its overlap.
    // Controller/path validation, oracle queries, allocators and eventual reclamation
    // retain their own costs; no whole-operation O(1) or global CPU gain is claimed.
    return execution ? install(plan, std::move(agent), *execution) : std::nullopt;
}
} // namespace rgn::motion_detail
