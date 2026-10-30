#include <rgn/engine/execution/driven_step_access.h>
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/session/execution/driven_step_access.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>

#include <optional>
#include <type_traits>
#include <utility>

namespace rgn {
namespace engine_detail {
// One synchronous command projection after facade request/traffic admission.
// No source selection by completion, model work, model identity or geometry.
NavigationServiceOutput
executeServiceStep(NavigationService& service,
                   NavigationAgentHandle agent,
                   const MovementState& state,
                   float deltaTime,
                   const NavigationDrivenForecast* dynamics,
                   const MovementState* actionProposal,
                   NavigationActionExecutionId execution,
                   NavigationMoveRequestId request,
                   std::optional<engine_detail::DrivenStepReceipt>* prepared) {
    if (actionProposal)
        return service.updateAction(agent, execution, request, state, *actionProposal, deltaTime);
    if (!dynamics)
        return service.update(agent, state, deltaTime);
    return prepared ? engine_detail::DrivenStepAccess::drive(
                          service, agent, *dynamics, deltaTime, *prepared)
                    : service.drive(agent, *dynamics, deltaTime);
}

} // namespace engine_detail

NavigationEngineFrame NavigationEngine::updateAction(NavigationEngineAgentHandle agent,
                                                     NavigationActionExecutionId execution,
                                                     NavigationMoveRequestId request,
                                                     const MovementState& observed,
                                                     const MovementState& proposed,
                                                     float deltaTime) {
    return updateImpl(agent, observed, deltaTime, nullptr, &proposed, execution, request);
}

NavigationEngineFrame NavigationEngine::update(NavigationEngineAgentHandle agent,
                                               const MovementState& state,
                                               float deltaTime) {
    return updateImpl(agent, state, deltaTime, nullptr);
}

NavigationEngineFrame
engine_detail::DrivenEngineAccess::drive(NavigationEngine& engine,
                                         NavigationEngineAgentHandle agent,
                                         const NavigationDrivenForecast& observed,
                                         float deltaTime,
                                         std::optional<DrivenStepReceipt>& receipt) {
    // Publish only after every fallible facade gate/frame conversion. The final
    // value transfers cannot throw; no receipt escapes if preparation throws.
    // Metadata is O(1) time/stack, without allocation or retained agent state.
    // Existing queries, callbacks, fitting, scheduling and locks retain their
    // owners and costs. This adapter claims no performance improvement.
    static_assert(std::is_nothrow_move_constructible_v<NavigationEngineFrame>);
    static_assert(std::is_nothrow_move_assignable_v<std::optional<DrivenStepReceipt>>);
    receipt.reset();
    std::optional<DrivenStepReceipt> prepared;
    auto frame = engine.updateImpl(
        agent, observed.observed.movementState(), deltaTime, &observed, nullptr, {}, {}, &prepared);
    if (frame.movement.valid && frame.driven)
        receipt = std::move(prepared);
    return frame;
}

NavigationEngineFrame NavigationEngine::drive(NavigationEngineAgentHandle agent,
                                              const NavigationDrivenForecast& observed,
                                              float deltaTime) {
    return updateImpl(agent, observed.observed.movementState(), deltaTime, &observed);
}

} // namespace rgn
