#pragma once
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>

#include <optional>

namespace rgn::engine_detail {
// Select one existing synchronous service command after facade admission.
// Every argument is borrowed for this call; no callback or state is retained.
// Only full-state driven execution produces the optional prepared receipt.
[[nodiscard]] NavigationServiceOutput
executeServiceStep(NavigationService& service,
                   NavigationAgentHandle agent,
                   const MovementState& state,
                   float deltaTime,
                   const NavigationDrivenForecast* dynamics,
                   const MovementState* actionProposal,
                   NavigationActionExecutionId execution,
                   NavigationMoveRequestId request,
                   std::optional<NavigationDrivenStepReceipt>* prepared);
} // namespace rgn::engine_detail
