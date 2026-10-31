#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/motion_driver_search.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>

#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "ground_continuation.h"

namespace rgn::test_lab::test::ground {
// Private test composition, NOT a public arrival/parking mode. The caller owns
// the source attempt, support lifetime, command permissions and physical budget.
// All settings are required; no hidden duration, margin, radius or weight.
struct GroundTerminalInput {
    const NavigationAgentProfile& agent;
    const TrajectoryConstraint& support;
    float clearance;
    Vec3 offset;
    Vec3 goal;
    float tolerance;
    Vec3 acceleration;
    physics_detail::VelocityControlMap map;
    Vec3 restingRequest;
    std::size_t approachSteps;
    std::size_t restingSteps;
    float interval;
    int sweeps;
};
struct PhysicsVelocitySequence {
    physics_detail::VelocityControlMap map;
    NavigationMotionControl approach;
    Vec3 restingRequest;
    std::size_t approachSteps;
    std::size_t restingSteps;
    float interval;
    [[nodiscard]] std::size_t size() const noexcept {
        return approachSteps + restingSteps;
    }
    [[nodiscard]] Vec3 at(std::size_t index) const noexcept {
        return index < approachSteps ? map.request(approach) : restingRequest;
    }
};
struct GroundTerminalCandidate {
    PhysicsVelocitySequence sequence;
    physics_detail::PhysicsContinuationCertificate certificate;
    std::size_t evaluations;
};

// Compose the EXISTING normalized-control search with whole physical sequences.
// Immediate feasibility is insufficient: certify actual derivatives/support over
// approach AND rest. Search minimizes final squared distance divided by the user's
// positive radius squared. Rest/inside-goal are final certificates, not relaxed
// search feasibility: an accepted sample may still yield a terminal refusal.
// A missing sampled solution is NOT global infeasibility. Backend/work failures
// terminate through their original typed error; no retry, grants or live writes.
// Every evaluation restarts the same closed branch and spends its parent credits.
// Re-evaluate the selected sequence before returning its factual certificate.
//
// N=approach+rest steps, E=existing search's bounded evaluator count (documented
// in motion_driver_search.h). O(E*N) replay orchestration plus that kernel's
// O(S*D^2*(R+1)*(B+1)) scalar work; O(D) local/returned values, no own allocation.
// Backend integration/restore, support callbacks, allocation/reclamation and
// diagnostics retain their costs. No optimization or CPU gain claimed.
template <physics_detail::LinearPhysicsBranch Branch>
[[nodiscard]] GroundTerminalCandidate prepareGroundTerminal(Branch& branch,
                                                            const GroundTerminalInput& input,
                                                            NavigationMotionControl previous) {
    const auto source = branch.linearSource();
    if (!source)
        throw physics_detail::PhysicsRolloutError{
            physics_detail::PhysicsBranchFailure::unsupportedSource, std::nullopt};
    if (!input.agent.valid() || !input.map.valid() || !input.goal.finite() || !input.offset.finite()
        || !input.restingRequest.finite() || !input.acceleration.finite() || !previous.valid()
        || !std::isfinite(input.tolerance) || input.tolerance <= 0 || !std::isfinite(input.interval)
        || input.interval <= 0 || input.sweeps <= 0 || input.approachSteps == 0
        || input.restingSteps == 0
        || input.approachSteps > std::numeric_limits<std::size_t>::max() - input.restingSteps)
        throw std::invalid_argument("invalid explicit terminal continuation settings");
    PhysicsVelocitySequence sequence{input.map,
                                     previous,
                                     input.restingRequest,
                                     input.approachSteps,
                                     input.restingSteps,
                                     input.interval};
    std::size_t evaluations{};
    const auto evaluate = [&](NavigationMotionControl control) {
        if (evaluations == std::numeric_limits<std::size_t>::max())
            throw std::overflow_error("terminal evaluation count exhausted");
        ++evaluations;
        auto commands = sequence;
        commands.approach = control;
        GroundContinuationPolicy policy{
            input.agent, input.support, input.clearance, input.offset, input.goal, input.tolerance};
        auto certificate = physics_detail::certifyPhysicsContinuation(
            branch,
            source->observation,
            input.acceleration,
            commands.size(),
            commands.interval,
            [&](std::size_t i) { return commands.at(i); },
            policy);
        if (!certificate.replay.succeeded)
            throw physics_detail::PhysicsRolloutError{certificate.replay.failure, certificate.last};
        const auto final = certificate.last.value().observation.position - input.offset;
        const double relative = std::hypot(double(final.x) - double(input.goal.x),
                                           double(final.y) - double(input.goal.y),
                                           double(final.z) - double(input.goal.z))
                                / double(input.tolerance);
        const double cost = relative * relative;
        if (!std::isfinite(cost))
            throw std::runtime_error("nonfinite terminal continuation objective");
        // A binary support violation expresses a failed predicate, not a tunable
        // penalty. The native dynamic violation is already nonnegative; feasible
        // sampled controls have zero of BOTH before comparing endpoint cost.
        const double violation =
            std::max(policy.maximumViolation, policy.supported == commands.size() ? 0. : 1.);
        return std::pair{motion_detail::MotionControlScore{cost, violation == 0, violation},
                         certificate};
    };
    auto score = [&](NavigationMotionControl control) { return evaluate(control).first; };
    const auto selected = motion_detail::selectMotionControl(score, previous, input.sweeps, true);
    sequence.approach = selected.control;
    auto final = evaluate(selected.control);
    return {sequence, final.second, evaluations};
}
} // namespace rgn::test_lab::test::ground
