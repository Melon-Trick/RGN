#pragma once

#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <memory>
#include <utility>

namespace beyond_the_stars {
/// Execution gate for one published spherical reservation. The host advances the table's
/// absolute simulation clock once per frame, before updating every participating agent.
/// This gate preserves the ordinary controller's terrain, acceleration and jerk contracts;
/// it refuses commands outside the reserved tube rather than teleporting or changing speed.
/// Departure delays must already be compatible with the controller's movement. Retiming,
/// action execution and observation-only agents are not supported by this gate.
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
} // namespace beyond_the_stars
