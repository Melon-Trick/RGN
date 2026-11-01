#pragma once

#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/driven_preparation.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>

#include <optional>

namespace rgn::engine_detail {
// Unadmitted synchronous input. Null producer is an invalid driven request,
// distinct from an absent driven input (ordinary movement). The owner validates
// before creating StepContext's NONNULL borrowed producer view. All references
// and the serialized producer outlive this call; none escapes to an agent.
// Intrinsic validity is not live-source freshness, host permission or a swept
// physics certificate. A captured producer retains its own source/work limits.
struct ServiceDrivenPreparation {
    const motion_detail::IDrivenMovementPreparation* preparation;
    const NavigationDrivenSettings& settings;
    const NavigationDrivenState& observed;

    [[nodiscard]] bool valid() const noexcept {
        return preparation && preparation->valid() && settings.valid() && observed.valid();
    }
};

// Private composition entry for the existing synchronous Service update. Same
// agent/formation/input/action gates and action/movement/finish owners as public
// update/drive. The public facade supplies the model adapter; other admitted
// producers require no stateless model shim. This is not a new public mode or
// authority, action predictor, external physics transaction or capability grant.
// No callbacks before the existing gates; exceptions preserve original effects.
// Logical publication still precedes separately owned host apply/acknowledgement.
// O(1) own binding/stack, no allocation, retained per-agent state or extra model
// evaluation; producer, validation, callbacks, allocation/reclamation and all
// existing stage costs remain separate. No CPU improvement claimed.
struct ServiceUpdate {
    [[nodiscard]] static NavigationServiceOutput
    update(NavigationService& service,
           NavigationAgentHandle agent,
           const MovementState& state,
           float deltaTime,
           const ServiceDrivenPreparation* dynamics,
           const MovementState* actionProposal = nullptr,
           std::optional<NavigationDrivenStepReceipt>* receipt = nullptr);
};
} // namespace rgn::engine_detail
