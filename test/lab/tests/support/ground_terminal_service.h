#pragma once

#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <optional>
#include <utility>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/velocity_control_map.h"
#include "ground_continuation.h"
#include "ground_terminal_driven.h"
#include "ground_terminal_execution.h"

namespace rgn::test_lab::test::ground {
// Prepare from the ACTUAL Service controller, not a cloned tracker. Composition
// owns execution, captured attempt, map and EMPTY lease slot for this serialized
// call and the later host apply/ack. It also binds the factual source derivative
// and explicit terminal rule. Native source/observation/interval gates remain
// with the frozen producer; this wrapper selects no algorithm or parking mode.
// No World pointer or policy/controller borrow survives preparation. The slot
// holds the same nonmovable lease after the Service callback returns; only its
// existing application owner may advance World, once logical admission succeeds.
// Refusal/throw never retries, resets credits, clears an occupied slot or grants
// another authority. Raw preparation refusal facts remain in that slot. The
// caller must abandon it on logical refusal and preserve actual host effects.
// For H remaining commands and R rule value size: O(H) existing complete replay
// plus O(1) wrapper work, O(R) owned rule/constant metadata and borrowed slot.
// No own heap or additional replay; rule copy/sequence, native intent/support,
// backend/callback/allocation/reclamation retain their costs. No CPU gain claim.
// Attempt type is a separate static capability, preserving scripted/backend
// substitutions without type erasure, a retained callback or per-frame heap.
template <physics_detail::PhysicsCommandSequence Sequence,
          GroundTerminalAttempt Attempt,
          GroundTerminalRule Rule = GroundArrivalRule>
class GroundTerminalServicePreparation final : public motion_detail::IDrivenMovementPreparation {
    using Execution = GroundTerminalExecution<Sequence, Rule>;

public:
    using Step = typename Execution::template PreparedStep<Attempt>;
    using Slot = std::optional<Step>;
    GroundTerminalServicePreparation(GroundTerminalExecution<Sequence, Rule>& execution,
                                     Attempt& attempt,
                                     Slot& destination,
                                     const physics_detail::VelocityControlMap& map,
                                     Vec3 offset,
                                     Vec3 sourceAcceleration,
                                     Rule rule)
        : execution_(execution), attempt_(attempt), destination_(destination), map_(map),
          offset_(offset), acceleration_(sourceAcceleration), rule_(std::move(rule)) {}
    [[nodiscard]] bool valid() const noexcept override {
        return !used_ && !destination_ && map_.valid() && offset_.finite()
               && acceleration_.finite();
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        origin.reset();
        NavigationDrivenMovement result;
        if (!valid())
            return result;
        used_ = true;
        result.status =
            motion_detail::drivenResponseRequestStatus(controller, settings, observed, interval);
        if (result.status != NavigationDrivenStatus::advanced)
            return result;
        const auto& plan = *controller.motionPlan();
        GroundPhysicalContinuation<Rule> policy{
            {controller.agent(), *plan.constraint(), plan.clearanceRadius(), offset_}, rule_};
        execution_.prepareInto(destination_, attempt_, policy, acceleration_);
        if (!destination_->prepared()) {
            result.status = NavigationDrivenStatus::commandRejected;
            result.modelSteps = destination_->result().certificate.replay.written;
            return result;
        }
        GroundTerminalDrivenPreparation captured{*destination_, map_, offset_};
        return captured.prepare(controller, settings, observed, interval, origin);
    }

private:
    Execution& execution_;
    Attempt& attempt_;
    Slot& destination_;
    const physics_detail::VelocityControlMap& map_;
    Vec3 offset_, acceleration_;
    [[no_unique_address]] const Rule rule_;
    mutable bool used_{};
};
} // namespace rgn::test_lab::test::ground
