#pragma once

#include <beyond_the_stars/motion/control/movement_controller.h>

namespace beyond_the_stars::motion_detail {
/// Exact command integration shared by native forecasts. Host physics/avoidance may differ.
inline void applyCommand(MovementState& state, const MovementCommand& command, float deltaTime) {
    state.position += command.desiredVelocity * deltaTime;
    state.velocity = command.desiredVelocity;
    state.acceleration = command.desiredAcceleration;
    state.forward = command.desiredForward;
    state.up = command.desiredUp;
}
} // namespace beyond_the_stars::motion_detail
