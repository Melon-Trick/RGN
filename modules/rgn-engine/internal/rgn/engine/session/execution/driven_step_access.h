#pragma once
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/driven_step_origin.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <optional>

namespace rgn::engine_detail {
// Facts from the owner of this applicable proposal. The terrain certificate is
// optional under its existing contract; neither fact grants physics authority.
// An observed-action acknowledgement records consumption of an observation,
// never a new prediction or permission to replay the completed action.
struct DrivenStepReceipt {
    motion_detail::DrivenStepOrigin origin;
    std::optional<TrajectoryConstraintStamp> constraint;
};

// Internal synchronous adapter to the existing service owner, not another
// runtime or execution authority. The output belongs to this call only; reset
// before callbacks and absent on refusal/exception, even if previously filled.
// No callback, observer bus, per-agent retained state or extra work credit.
struct DrivenStepAccess final {
    [[nodiscard]] static NavigationServiceOutput drive(NavigationService& service,
                                                       NavigationAgentHandle agent,
                                                       const NavigationDrivenForecast& observed,
                                                       float deltaTime,
                                                       std::optional<DrivenStepReceipt>& receipt);
};
} // namespace rgn::engine_detail
