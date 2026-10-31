#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cstddef>

#include "../../src/physics/continuation.h"

namespace rgn::test_lab::test::ground {
// Test-only Ground domain adapter. Reuse native actual-derivative and swept leaf
// checks; center/anchor conversion and the resolved endpoint/radius are explicit.
// No route mutation, radius reduction, contact assumption or actuation authority.
struct GroundContinuationPolicy {
    const NavigationAgentProfile& agent;
    const TrajectoryConstraint& support;
    float clearance;
    Vec3 offset;
    Vec3 goal;
    float tolerance;
    double maximumViolation{};
    std::size_t supported{}, inactive{};

    [[nodiscard]] physics_detail::PhysicsContinuationFailure
    step(const PhysicsState& before, Vec3 acceleration, const PhysicsState& after, float interval) {
        const auto violation = motion_detail::drivenVelocityViolation(
            agent, before.velocity, acceleration, after.velocity, interval);
        maximumViolation = std::max(maximumViolation, violation);
        const bool allowed =
            support.permitsSegment(before.position - offset, after.position - offset, clearance);
        supported += allowed ? 1U : 0U;
        inactive += after.active ? 0U : 1U;
        if (violation != 0)
            return physics_detail::PhysicsContinuationFailure::dynamics;
        return allowed ? physics_detail::PhysicsContinuationFailure::none
                       : physics_detail::PhysicsContinuationFailure::support;
    }
    [[nodiscard]] physics_detail::PhysicsContinuationFailure terminal(const PhysicsState& last,
                                                                      Vec3 acceleration) const {
        return last.velocity == Vec3{} && acceleration == Vec3{}
                       && distance(last.position - offset, goal) <= tolerance
                   ? physics_detail::PhysicsContinuationFailure::none
                   : physics_detail::PhysicsContinuationFailure::terminal;
    }
};
} // namespace rgn::test_lab::test::ground
