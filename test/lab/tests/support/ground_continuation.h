#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <concepts>
#include <cstddef>

#include "../../src/physics/continuation.h"

namespace rgn::test_lab::test::ground {
// Test-only Ground domain adapter. Reuse native actual-derivative and swept leaf
// checks; center/anchor conversion and the resolved endpoint/radius are explicit.
// No route mutation, radius reduction, contact assumption or actuation authority.
struct GroundContinuationSteps {
    const NavigationAgentProfile& agent;
    const TrajectoryConstraint& support;
    float clearance;
    Vec3 offset;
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
};

// Pure terminal property of an already checked finite replay. This says only
// that two consecutive observed velocities are zero, not that the body arrived
// anywhere, can resist future disturbances, or has permission to execute.
struct GroundRestRule {
    [[nodiscard]] physics_detail::PhysicsContinuationFailure
    operator()(const PhysicsState& last, Vec3 acceleration, Vec3) const {
        return last.velocity == Vec3{} && acceleration == Vec3{}
                   ? physics_detail::PhysicsContinuationFailure::none
                   : physics_detail::PhysicsContinuationFailure::terminal;
    }
};

// Arrival adds the owning goal region to the same physical rest property.
// Values have no authority/source borrow; replay owns their validity/lifetime.
struct GroundArrivalRule {
    Vec3 goal;
    float tolerance;
    [[nodiscard]] physics_detail::PhysicsContinuationFailure
    operator()(const PhysicsState& last, Vec3 acceleration, Vec3 offset) const {
        return GroundRestRule{}(last, acceleration, offset)
                           == physics_detail::PhysicsContinuationFailure::none
                       && distance(last.position - offset, goal) <= tolerance
                   ? physics_detail::PhysicsContinuationFailure::none
                   : physics_detail::PhysicsContinuationFailure::terminal;
    }
};

template <class Rule>
concept GroundTerminalRule =
    requires(const Rule& rule, const PhysicsState& state, Vec3 acceleration, Vec3 offset) {
        {
            rule(state, acceleration, offset)
        } -> std::same_as<physics_detail::PhysicsContinuationFailure>;
    };

// Static domain composition for the existing PhysicsContinuationPolicy port.
// Step dynamics/support have one owner; composition chooses terminal properties.
// References to profile/support last only for the synchronous replay. No new
// source, callback, history, allocation, mutation or execution authority.
// O(1) own forwarding/value work per call; underlying native/oracle/replay and
// allocation/reclamation costs retain their owners. No speedup is claimed.
template <GroundTerminalRule Rule>
struct GroundPhysicalContinuation {
    GroundContinuationSteps steps;
    [[no_unique_address]] Rule terminalRule;

    GroundPhysicalContinuation(GroundContinuationSteps checks, Rule rule)
        : steps(checks), terminalRule(rule) {}
    // Preserve the historical arrival construction and its exact predicates.
    GroundPhysicalContinuation(const NavigationAgentProfile& agent,
                               const TrajectoryConstraint& support,
                               float clearance,
                               Vec3 offset,
                               Vec3 goal,
                               float tolerance)
        requires std::same_as<Rule, GroundArrivalRule>
        : steps{agent, support, clearance, offset}, terminalRule{goal, tolerance} {}

    [[nodiscard]] physics_detail::PhysicsContinuationFailure
    step(const PhysicsState& before, Vec3 acceleration, const PhysicsState& after, float interval) {
        return steps.step(before, acceleration, after, interval);
    }
    [[nodiscard]] physics_detail::PhysicsContinuationFailure terminal(const PhysicsState& last,
                                                                      Vec3 acceleration) const {
        return terminalRule(last, acceleration, steps.offset);
    }
};

using GroundContinuationPolicy = GroundPhysicalContinuation<GroundArrivalRule>;
using GroundStoppingPolicy = GroundPhysicalContinuation<GroundRestRule>;
static_assert(physics_detail::PhysicsContinuationPolicy<GroundContinuationPolicy>);
static_assert(physics_detail::PhysicsContinuationPolicy<GroundStoppingPolicy>);
} // namespace rgn::test_lab::test::ground
