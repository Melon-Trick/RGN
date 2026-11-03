#pragma once

#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/prediction/driven_preview.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <concepts>
#include <cstddef>
#include <optional>
#include <stdexcept>

#include "context.h"
#include "motion_driver_rollout.h"
#include "velocity_control_map.h"

namespace rgn::test_lab::physics_detail {
struct PhysicsDrivenPreparationInput {
    const motion_detail::IMotionDriverRollout& original;
    const NavigationDrivenSettings& settings;
    const NavigationDrivenState& observed;
    const VelocityControlMap& control;
    Vec3 anchorOffset;
    float interval;
    const motion_detail::IDrivenIntentSelection* selection;
};
struct PhysicsDrivenPreparation {
    motion_detail::DrivenStepPreparation step;
    std::size_t previewSteps{};
    bool requested{};
    bool anticipated{};
};
// Static composition boundary: withCurrentSource supplies a synchronous linear
// replay source, never a World or an escaping view. Original rollout, map,
// offset, observation and branch belong to the SAME immutable capture. All
// borrowed inputs/selector/origin last only for this call; caller serializes
// source mutation and owns later source/permission/application acknowledgement.
// The shared native owner selects limits, tracking rollback and the final fit.
// Only a prefix source changes: one explicit root restart, then one scoped
// current source per requested step. Each actual fit restarts its own capture;
// the final callback always uses the original rollout/observation, independently
// of the worker's last future pose. No clone, retry, refund or authority transfer.
// For N configured preview steps: O(N) own bookkeeping, O(1) stack/no allocation
// or history. Each capture/restore copies O(S) serialized bytes inside the
// admitted buffer; fitting, geometry, backend, callbacks and reclamation keep
// their own costs. All work stays on the branch's cumulative parent ledger.
template <class Branch>
concept ContinuingPhysicsBranch = LinearPhysicsBranch<Branch> && requires(Branch& branch) {
    {
        branch.withCurrentSource(
            []<LinearPhysicsBranch Source>(Source & source) { return source.linearSource(); })
    } -> std::same_as<std::optional<PhysicsLinearBranchSource>>;
};
template <ContinuingPhysicsBranch Branch>
[[nodiscard]] PhysicsDrivenPreparation
preparePhysicalDrivenMovement(MovementController& controller,
                              Branch& branch,
                              const PhysicsDrivenPreparationInput& input,
                              std::optional<NavigationDrivenStepOrigin>* origin) {
    if (origin)
        origin->reset();
    PhysicsDrivenPreparation result;
    result.requested = motion_detail::requiresDrivenPreview(
        controller, input.original, input.settings, input.observed, input.interval);
    bool started{};
    result.step = motion_detail::preparePredictedDrivenMovement(
        controller,
        input.observed,
        result.requested,
        [&](MovementController& owner, const NavigationDrivenState& observed) {
            if (!started) {
                const auto restart = branch.restart();
                if (restart != PhysicsBranchFailure::none)
                    throw PhysicsRolloutError{restart, std::nullopt};
                started = true;
            }
            return branch.withCurrentSource([&](auto& source) {
                const PhysicsMotionDriverRollout rollout{source, input.control, input.anchorOffset};
                ++result.previewSteps;
                return motion_detail::prepareDrivenStep(owner,
                                                        rollout,
                                                        input.settings,
                                                        observed,
                                                        input.interval,
                                                        false,
                                                        nullptr,
                                                        input.selection);
            });
        },
        [&](MovementController& owner,
            const NavigationDrivenState& observed,
            bool anticipate,
            std::optional<NavigationDrivenStepOrigin>* selected) {
            result.anticipated = anticipate;
            return motion_detail::prepareDrivenStep(owner,
                                                    input.original,
                                                    input.settings,
                                                    observed,
                                                    input.interval,
                                                    anticipate,
                                                    selected,
                                                    input.selection);
        },
        origin);
    return result;
}

// Complete ordinary-body producer for the SAME closed capture, behind Motion's
// shared admission port. The caller owns branch/workspace/work, original rollout
// and immutable map through this noncopyable adapter. All must outlive it; map,
// offset and original rollout must describe that branch's source. No World is
// borrowed or changed. Settings/observation/origin are borrowed for prepare only.
// Intent alternatives remain in their owning composition: this port selects no
// deferral strategy and never turns an absent body into a fallback or permission.
// Native limits/support/prefix rollback and raw failures stay with the existing
// preparation. Admission and live source/permission/application acknowledgement
// stay with the caller. No source recapture, credit reset or authority transfer.
// O(1) own binding/stack and retained references; existing O(N) prefix bookkeeping
// for N configured steps, fitting, restore/capture, geometry/backend/callback,
// allocation/reclamation costs remain separate. No extra evaluation or CPU gain.
template <ContinuingPhysicsBranch Branch>
class PhysicsDrivenMovementPreparation final : public motion_detail::IDrivenMovementPreparation {
public:
    PhysicsDrivenMovementPreparation(Branch& branch,
                                     const motion_detail::IMotionDriverRollout& original,
                                     const VelocityControlMap& control,
                                     Vec3 anchorOffset) noexcept
        : branch_(branch), original_(original), control_(control), anchorOffset_(anchorOffset) {}
    [[nodiscard]] bool valid() const noexcept override {
        return original_.valid();
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        auto result = preparePhysicalDrivenMovement(
            controller,
            branch_,
            {original_, settings, observed, control_, anchorOffset_, interval, nullptr},
            &origin);
        if (result.step.deferredIntent) {
            origin.reset();
            throw std::logic_error("ordinary physical producer deferred body preparation");
        }
        return result.step.movement;
    }

private:
    Branch& branch_;
    const motion_detail::IMotionDriverRollout& original_;
    const VelocityControlMap& control_;
    Vec3 anchorOffset_;
};
} // namespace rgn::test_lab::physics_detail
