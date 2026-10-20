#pragma once

#include <rgn/motion/constraints/float_lattice.h>
#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/control/movement_controller.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <span>

namespace rgn::motion_detail {
// Existing finite binary32 recertification stencil: up to four adjacent values
// per coordinate (729 endpoints), then explicit refusal. This is not a physical
// tolerance and never enlarges velocity/acceleration/jerk limits.
inline constexpr int physicalStepRepairExtent = 4;

/// Preserve a bounded-jerk continuation as well as the immediate physical limits.
/// An observation outside the feasible envelope is explicitly refused.
inline bool enforceVelocityEnvelope(const NavigationAgentProfile& agent,
                                    const MovementState& state,
                                    float dt,
                                    MovementCommand& command) {
    const auto permitted = [&](Vec3 velocity) {
        return permitsKinematicVelocity(velocity,
                                        state.velocity,
                                        state.acceleration,
                                        agent.maximumSpeed,
                                        agent.maximumAcceleration,
                                        agent.maximumDeceleration,
                                        agent.maximumJerk,
                                        dt);
    };
    if (permitted(command.desiredVelocity)) {
        command.desiredAcceleration = (command.desiredVelocity - state.velocity) / dt;
        command.desiredJerk = (command.desiredAcceleration - state.acceleration) / dt;
        return true;
    }
    auto balls = kinematicVelocityBalls(state.velocity,
                                        state.acceleration,
                                        agent.maximumSpeed,
                                        agent.maximumAcceleration,
                                        agent.maximumDeceleration,
                                        agent.maximumJerk,
                                        dt);
    const double margin = std::min(std::min(balls[1].radius, balls[2].radius) * .0001,
                                   16.0 * double(std::numeric_limits<float>::epsilon())
                                       * std::max(1.0, double(agent.maximumSpeed)));
    for (auto& ball : balls)
        ball.radius = std::max(0., ball.radius - margin);
    const auto immediate = std::span<const VelocityBall>(balls).first(3);
    const auto projected = projectVelocity(command.desiredVelocity, immediate, {}, {512, margin});
    Vec3 selected = projected.velocity;
    if (projected.status != VelocityProjectionStatus::success || !permitted(selected)) {
        const auto braking =
            brakingVelocity(state.velocity, state.acceleration, agent.maximumJerk, dt);
        bool certified = permitted(braking);
        selected = braking;
        if (!certified) {
            // Near tangency, rounding each component can require several ULPs in
            // another component to remain inside both speed and jerk spheres.
            // Search a bounded float lattice; never enlarge the physical limits.
            certified = visitFloatLattice<physicalStepRepairExtent>(braking, [&](Vec3 candidate) {
                if (!permitted(candidate))
                    return false;
                selected = candidate;
                return true;
            });
        }
        if (!certified) {
            certified =
                visitMetricFloatLattice(braking, physicalStepRepairExtent, [&](Vec3 candidate) {
                    if (!permitted(candidate))
                        return false;
                    selected = candidate;
                    return true;
                });
        }
        if (!certified) {
            return false;
        }
        const auto target = projected.status == VelocityProjectionStatus::success
                                ? projected.velocity
                                : command.desiredVelocity;
        const auto origin = selected;
        float low = 0, high = 1;
        for (unsigned iteration = 0; iteration < 16; ++iteration) {
            const float fraction = (low + high) * .5F;
            const auto candidate = origin + (target - origin) * fraction;
            if (permitted(candidate)) {
                low = fraction;
                selected = candidate;
            } else {
                high = fraction;
            }
        }
    }
    command.desiredVelocity = selected;
    command.desiredAcceleration = (selected - state.velocity) / dt;
    command.desiredJerk = (command.desiredAcceleration - state.acceleration) / dt;
    return true;
}
} // namespace rgn::motion_detail
