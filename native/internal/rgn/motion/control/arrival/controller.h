#pragma once
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>

#include <optional>
namespace rgn::motion_detail {
/// Fixed-world, single Ground span with retained support and no action departure.
/// This capability check and execution adaptation are shared by reserved/reactive owners.
[[nodiscard]] bool supportsFixedGroundArrivalPlan(const MotionPlan& plan);
/// Borrow the original user settings unchanged and derive only the execution subset precision.
/// Refuse nonpositive, nonfinite or enlarged precision. The caller certifies containment and
/// terrain, retains the resulting plan and owns physical admission/publication.
[[nodiscard]] std::optional<MovementController>
makeArrivalRegionController(const MotionPlan& plan,
                            const NavigationAgentProfile& agent,
                            const MovementControllerSettings& settings,
                            std::optional<float> arrivalPrecision = std::nullopt);
/// Same adaptation with an already admitted private profile. Transfers its identifier
/// arrays rather than copying them after a host oracle may have changed live inputs.
[[nodiscard]] std::optional<MovementController>
makeArrivalRegionController(const MotionPlan& plan,
                            NavigationAgentProfile&& agent,
                            const MovementControllerSettings& settings,
                            std::optional<float> arrivalPrecision = std::nullopt);
} // namespace rgn::motion_detail
