#pragma once

#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/models/navigation_motion_model.h>

#include <optional>

namespace rgn::motion_detail {
// Synchronous candidate producer, not admission or body authority. Composition
// borrows one model/captured source whose lifetime and serialized validity cover
// this call. Settings, observation, controller and origin never escape. No live
// host mutation, controller replacement, reentry, retry or work-credit renewal.
// A complete candidate carries its computational origin and actual work count;
// this is not a new terrain/contact/host certificate. Failure clears origin and
// preserves its spent work; exceptions retain their original type/effects.
// Preparation may commit provisional tracking on success. A consumer with later
// admission owns an OUTER ControllerStepTransaction, including producer throws.
// valid() observes intrinsic producer validity only, with no model integration.
// Each implementation retains its fitting/capture/callback/resource costs.
class IDrivenMovementPreparation {
public:
    IDrivenMovementPreparation() = default;
    virtual ~IDrivenMovementPreparation() = default;
    IDrivenMovementPreparation(const IDrivenMovementPreparation&) = delete;
    IDrivenMovementPreparation& operator=(const IDrivenMovementPreparation&) = delete;
    IDrivenMovementPreparation(IDrivenMovementPreparation&&) = delete;
    IDrivenMovementPreparation& operator=(IDrivenMovementPreparation&&) = delete;
    [[nodiscard]] virtual bool valid() const noexcept = 0;
    [[nodiscard]] virtual NavigationDrivenMovement
    prepare(MovementController&,
            const NavigationDrivenSettings&,
            const NavigationDrivenState&,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const = 0;
};

// Existing public model behavior, selected by composition. Stack-only borrow;
// no captured World, allocation, new model call or per-agent retained state.
// O(1) own dispatch/storage; existing driver/preview/geometry/model/callback,
// allocation/reclamation costs remain unchanged and excluded. No CPU gain.
class ModelDrivenMovementPreparation final : public IDrivenMovementPreparation {
public:
    explicit ModelDrivenMovementPreparation(const INavigationMotionModel& model) noexcept
        : model_(model) {}
    [[nodiscard]] bool valid() const noexcept override {
        return model_.valid();
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        return driveMovement(controller, model_, settings, observed, interval, origin);
    }

private:
    const INavigationMotionModel& model_;
};

// Same reserved hold, complete-candidate admission and rollback as the public
// model entry point. The producer is called at most once, only outside an
// eligible explicit host hold. Reservation refusal never retries production or
// refunds its work. This commits internal tracking, never external host physics.
// O(1) own dispatch/retained space in addition to existing producer, controller,
// reservation-query/callback/allocation/reclamation costs. No new public mode.
[[nodiscard]] NavigationReservedDrivenMovement
executeReservedDrivenPreparation(MovementController& controller,
                                 const IDrivenMovementPreparation& preparation,
                                 const NavigationDrivenSettings& dynamics,
                                 const NavigationDrivenState& observed,
                                 const NavigationReservationExecution& execution,
                                 float deltaTime,
                                 std::optional<NavigationDrivenStepOrigin>& origin);
} // namespace rgn::motion_detail
