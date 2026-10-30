#pragma once
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/session/execution/driven_step_access.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>

#include <optional>

namespace rgn::engine_detail {
// Per-call adapter to the existing facade owner. Clear the caller's receipt
// before validation, async observation, traffic or user callbacks. Keep the
// service's prepared facts local until the facade returns an applicable body;
// a queued destination may retain that body while suppressing its command.
// Refusal/exception publishes no receipt and does not refund existing work.
// No runtime, agent state, lock, callback, retry or physics authority is added.
struct DrivenEngineAccess final {
    [[nodiscard]] static NavigationEngineFrame drive(NavigationEngine& engine,
                                                     NavigationEngineAgentHandle agent,
                                                     const NavigationDrivenForecast& observed,
                                                     float deltaTime,
                                                     std::optional<DrivenStepReceipt>& receipt);
};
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
                   std::optional<DrivenStepReceipt>* prepared);
} // namespace rgn::engine_detail
