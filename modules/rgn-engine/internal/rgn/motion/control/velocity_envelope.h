#pragma once

#include <rgn/motion/constraints/float_lattice.h>
#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/control/movement_controller.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>

namespace rgn::motion_detail {
// Existing finite binary32 recertification stencil: up to four adjacent values
// per coordinate (729 endpoints), then explicit refusal. This is not a physical
// tolerance and never enlarges velocity/acceleration/jerk limits.
inline constexpr int physicalStepRepairExtent = 4;

/// Limit a numerical proposal inset to the geometry actually available. Uniformly
/// eroding two radii by m preserves their overlap only if 2*m <= r1+r2-distance;
/// no individual radius may become negative either. This necessary bound does
/// not assert joint feasibility. Original constraints and the independent float
/// dynamics certificate remain the only admission authority.
/// B balls cost O(B^2) time/O(1) auxiliary and retained memory, no allocation,
/// callbacks or reclamation. Here B=3 immediate physical spheres, hence three
/// pair visits. This repairs numerical preparation, not a CPU optimization.
inline double velocityEnvelopeInwardMargin(std::span<const VelocityBall> balls, double requested) {
    double margin = requested;
    for (std::size_t i = 0; i < balls.size(); ++i) {
        margin = std::min(margin, balls[i].radius);
        for (std::size_t j = 0; j < i; ++j) {
            const auto& a = balls[i];
            const auto& b = balls[j];
            const double separation = std::hypot(double(a.center.x) - double(b.center.x),
                                                 double(a.center.y) - double(b.center.y),
                                                 double(a.center.z) - double(b.center.z));
            margin = std::min(margin, std::max(0., (a.radius + b.radius - separation) / 2.));
        }
    }
    return margin;
}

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
    const auto balls = kinematicVelocityBalls(state.velocity,
                                              state.acceleration,
                                              agent.maximumSpeed,
                                              agent.maximumAcceleration,
                                              agent.maximumDeceleration,
                                              agent.maximumJerk,
                                              dt);
    const double requestedMargin = std::min(std::min(balls[1].radius, balls[2].radius) * .0001,
                                            16.0 * double(std::numeric_limits<float>::epsilon())
                                                * std::max(1.0, double(agent.maximumSpeed)));
    const auto immediate = std::span<const VelocityBall>(balls).first(3);
    const double margin = velocityEnvelopeInwardMargin(immediate, requestedMargin);
    const auto braking = brakingVelocity(state.velocity, state.acceleration, agent.maximumJerk, dt);
    const bool brakingPermitted = permitted(braking);
    // A real-valued maximal-jerk decay can round to an uncertifiable velocity.
    // If that anchor is unavailable, project the rest preference through the SAME
    // spheres and existing iteration limit to find another continuation. Zero is
    // a proposal objective, never an instantaneous published stop. Apply numerical
    // inset once, inside the projector; shrinking its inputs as well can erase a
    // thin feasible lens. Every selected float still needs the unchanged oracle.
    const auto preferred = brakingPermitted ? command.desiredVelocity : Vec3{};
    const auto projected = projectVelocity(preferred, immediate, {}, {512, margin});
    Vec3 selected = projected.velocity;
    if (projected.status != VelocityProjectionStatus::success || !permitted(selected)) {
        bool certified = brakingPermitted;
        selected = braking;
        const auto accept = [&](Vec3 candidate) {
            if (!permitted(candidate))
                return false;
            selected = candidate;
            return true;
        };
        if (!certified) {
            // Near tangency, rounding each component can require several ULPs in
            // another component to remain inside both speed and jerk spheres.
            // Search a bounded float lattice; never enlarge the physical limits.
            certified = visitFloatLattice<physicalStepRepairExtent>(braking, accept);
        }
        if (!certified) {
            certified =
                visitKinematicVelocityLattice<physicalStepRepairExtent>(braking,
                                                                        state.velocity,
                                                                        state.acceleration,
                                                                        agent.maximumSpeed,
                                                                        agent.maximumAcceleration,
                                                                        agent.maximumDeceleration,
                                                                        agent.maximumJerk,
                                                                        dt,
                                                                        accept);
        }
        if (!certified) {
            // Keep every previously certified result and its search order. Only
            // after the old decay-centred repairs fail, centre the same bounded
            // coupled grid at the rest-side extremum of the true jerk sphere.
            // The grid extent and projector's iteration limit are unchanged.
            // This adds at most 729 pure certificate calls (existing E=4),
            // O(E^2) work for n=2E+1 coordinates, O(E) stack and no
            // allocation/retained storage; arithmetic certificate cost is separate.
            // It is a feasibility repair, not an
            // asymptotic or measured CPU improvement. No physical limit, caller
            // quota, callback grant, work refund or prediction horizon changes.
            const auto rest =
                minimumNormJerkProposal(state.velocity, state.acceleration, agent.maximumJerk, dt);
            certified =
                visitKinematicVelocityLattice<physicalStepRepairExtent>(rest,
                                                                        state.velocity,
                                                                        state.acceleration,
                                                                        agent.maximumSpeed,
                                                                        agent.maximumAcceleration,
                                                                        agent.maximumDeceleration,
                                                                        agent.maximumJerk,
                                                                        dt,
                                                                        accept);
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
