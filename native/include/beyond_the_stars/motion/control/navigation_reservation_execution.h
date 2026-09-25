#pragma once

#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <memory>
#include <utility>

namespace beyond_the_stars {
/// Execution gate for one published spherical reservation. The host advances the table's
/// absolute simulation clock once per frame, before updating every participating agent.
/// This gate preserves the ordinary controller's terrain, acceleration and jerk contracts;
/// it refuses commands outside the reserved tube rather than teleporting or changing speed.
/// Stationary waits covering the entire update are executed without advancing the controller.
/// A body with nonzero velocity/acceleration must have a compatible braking schedule; the gate
/// never forces it to rest. Retiming and observation-only agents remain unsupported.
/// Continuous controllers and pure action proposals use their respective execution functions;
/// Engine composes external actions through updateAction(); callbacks with physical side effects
/// require a pure host proposal adapter.
/// One table/identity may bind to only one agent per service. The host must preserve that
/// uniqueness across different engines/services too. Serialize table publication with updates
/// and application of commands; a later concurrent replacement cannot revoke a returned command.
struct NavigationReservationExecution {
    std::shared_ptr<const NavigationReservations> table;
    std::uint64_t revision{}, identity{};
    float radius{};
    Vec3 centerOffset{};

    NavigationReservationExecution& source(std::shared_ptr<const NavigationReservations> value) {
        table = std::move(value);
        return *this;
    }
    NavigationReservationExecution& owner(std::uint64_t generation, std::uint64_t agent) noexcept {
        revision = generation;
        identity = agent;
        return *this;
    }
    /// Supply an enclosing sphere in the fixed world frame. Its centre is the navigation
    /// anchor plus offset; no assumption about feet/pelvis/body shape is made by the engine.
    NavigationReservationExecution& body(float value, Vec3 offset = {}) noexcept {
        radius = value;
        centerOffset = offset;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept {
        return table && revision != 0 && identity != 0 && std::isfinite(radius) && radius >= 0
               && centerOffset.finite();
    }
};
struct NavigationReservedMovement {
    MovementCommand movement;
    NavigationReservationConflict reservation{ReservationStatus::invalidRequest};
    bool waiting{};
};
/// Shared Engine/host/Studio execution of a reserved controller step. On rejection no movement
/// is authorized; the caller must keep the physical occupancy and recover before resuming.
/// Rejected proposals preserve the controller's cursors/progress without copying its route.
/// actionDeparture selects the neutral handoff tick emitted by NavigationService at a departure;
/// it preserves transition momentum semantics instead of imposing final goal braking.
[[nodiscard]] NavigationReservedMovement
executeReservedMovement(MovementController& controller,
                        const NavigationReservationExecution& execution,
                        const MovementState& state,
                        float deltaTime,
                        bool actionDeparture = false);
} // namespace beyond_the_stars
