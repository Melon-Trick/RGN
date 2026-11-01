#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/motion_driver_search.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "ground_continuation.h"

namespace rgn::test_lab::test::ground {
// Shared synchronous domain inputs. No destination, clock refresh or authority.
struct GroundSequenceInput {
    const NavigationAgentProfile& agent;
    const TrajectoryConstraint& support;
    float clearance;
    Vec3 offset;
    Vec3 acceleration;
    int sweeps;
};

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
    int sweeps;
    [[nodiscard]] GroundSequenceInput sequenceInput() const {
        return {agent, support, clearance, offset, acceleration, sweeps};
    }
};
// Purpose is part of the candidate type: a rest-only certificate cannot enter
// an arrival executor. These are owned forecast facts, never an application grant.
template <physics_detail::PhysicsCommandSequence Sequence, GroundTerminalRule Rule>
struct GroundSequenceCandidate {
    Sequence sequence;
    physics_detail::PhysicsContinuationCertificate certificate;
    std::size_t evaluations;
};
template <physics_detail::PhysicsCommandSequence Sequence>
using GroundTerminalCandidate = GroundSequenceCandidate<Sequence, GroundArrivalRule>;
template <physics_detail::PhysicsCommandSequence Sequence>
using GroundStoppingCandidate = GroundSequenceCandidate<Sequence, GroundRestRule>;

struct GroundArrivalPurpose {
    using Rule = GroundArrivalRule;
    Rule terminal;
    [[nodiscard]] Rule rule() const {
        return terminal;
    }
    [[nodiscard]] double cost(const PhysicsState& last, Vec3 offset) const {
        const auto final = last.position - offset;
        const double relative = std::hypot(double(final.x) - double(terminal.goal.x),
                                           double(final.y) - double(terminal.goal.y),
                                           double(final.z) - double(terminal.goal.z))
                                / double(terminal.tolerance);
        return relative * relative;
    }
};
// No invented goal/radius or tunable penalty. Squared terminal speed only ranks
// proposals; the complete native/support/rest certificate remains mandatory.
struct GroundStoppingPurpose {
    using Rule = GroundRestRule;
    [[nodiscard]] Rule rule() const {
        return {};
    }
    [[nodiscard]] double cost(const PhysicsState& last, Vec3) const {
        const double speed =
            std::hypot(double(last.velocity.x), double(last.velocity.y), double(last.velocity.z));
        return speed * speed;
    }
};
// Pure owned purpose, borrowed only during preparation. No evaluator/branch or
// World escapes; errors propagate with already charged work, without retry.
template <class Purpose>
concept GroundSequencePurpose =
    GroundTerminalRule<typename Purpose::Rule>
    && requires(const Purpose& purpose, const PhysicsState& state, Vec3 offset) {
           { purpose.rule() } -> std::same_as<typename Purpose::Rule>;
           { purpose.cost(state, offset) } -> std::same_as<double>;
       };

// Compose the EXISTING normalized-control search with whole physical sequences.
// Immediate feasibility is insufficient: certify actual derivatives/support over
// approach AND rest. Arrival minimizes final squared distance divided by the
// user's positive radius squared; stopping minimizes squared terminal speed.
// Rest/inside-goal remain final certificates, not relaxed search feasibility.
// If objective selection lacks a complete certificate, retain
// the best fully certified sampled control instead. An endpoint closer to the
// goal cannot displace an already observed full stop inside the goal region.
// A missing sampled solution is NOT global infeasibility. Backend/work failures
// terminate through their original typed error; no retry, grants or live writes.
// Every evaluation restarts the same closed branch and spends its parent credits.
// Re-evaluate every returned selection; cached facts never authorize execution.
// Keep the original choice/work when its independent certificate is complete.
// Otherwise assess the remembered control once, on the SAME capture/ledger. Any
// refusal/exception there remains final; do not return an older certificate.
//
// The prototype binds immutable family settings and its initial normalized
// control. Each withControl result owns its commands; no prototype/factory or
// evaluator reference escapes into the candidate. Count/interval stay fixed.
// N=sequence steps, E=existing search's bounded evaluator count (documented
// in motion_driver_search.h), V=owned sequence value size. O(E*N) replay
// orchestration plus that kernel's O(S*D^2*(R+1)*(B+1)) scalar work;
// at most two final whole-sequence assessments, both counted/charged. Remembering
// one complete control costs O(D) per accepted improvement and O(D) stack, no
// trajectory/history allocation. O(V+D) local/returned values. Default V=O(D).
// Sequence validation/construction/access, backend integration/restore, support
// callbacks, allocation/reclamation and diagnostics retain their declared costs.
// No optimization or CPU gain claimed; original default sample order preserved.
// Internal kernel: wrappers below have validated source/settings/prototype and
// keep their original validation order. Purpose supplies ONLY terminal semantics
// and objective. Sample order, charged replay, certified retention and final
// recheck are shared, with the same O(E*N)/O(V+D) costs described above.
template <physics_detail::LinearPhysicsBranch Branch,
          physics_detail::PhysicsControlSequence Sequence,
          GroundSequencePurpose Purpose>
[[nodiscard]] GroundSequenceCandidate<Sequence, typename Purpose::Rule>
prepareGroundSequence(Branch& branch,
                      const physics_detail::PhysicsLinearBranchSource& source,
                      const GroundSequenceInput& input,
                      const Sequence& prototype,
                      const Purpose& purpose) {
    const auto previous = prototype.control();
    std::size_t evaluations{};
    std::optional<std::pair<double, NavigationMotionControl>> certified;
    const auto evaluate = [&](NavigationMotionControl control) {
        if (evaluations == std::numeric_limits<std::size_t>::max())
            throw std::overflow_error("terminal evaluation count exhausted");
        ++evaluations;
        const auto commands = prototype.withControl(control);
        GroundPhysicalContinuation<typename Purpose::Rule> policy{
            {input.agent, input.support, input.clearance, input.offset}, purpose.rule()};
        auto certificate = physics_detail::certifyPhysicsContinuation(
            branch,
            source.observation,
            input.acceleration,
            commands.size(),
            commands.interval(),
            [&](std::size_t i) { return commands.at(i); },
            policy);
        if (!certificate.replay.succeeded)
            throw physics_detail::PhysicsRolloutError{certificate.replay.failure, certificate.last};
        const double cost = purpose.cost(certificate.last.value().observation, input.offset);
        if (!std::isfinite(cost))
            throw std::runtime_error("nonfinite terminal continuation objective");
        // A binary support violation expresses a failed predicate, not a tunable
        // penalty. The native dynamic violation is already nonnegative; feasible
        // sampled controls have zero of BOTH before comparing endpoint cost.
        const double violation = std::max(policy.steps.maximumViolation,
                                          policy.steps.supported == commands.size() ? 0. : 1.);
        if (certificate.accepted() && (!certified || cost < certified->first))
            certified = std::pair{cost, control};
        return std::pair{motion_detail::MotionControlScore{cost, violation == 0, violation},
                         certificate};
    };
    auto score = [&](NavigationMotionControl control) { return evaluate(control).first; };
    const auto selected = motion_detail::selectMotionControl(score, previous, input.sweeps, true);
    const auto sequence = prototype.withControl(selected.control);
    const auto final = evaluate(selected.control);
    if (!final.second.accepted() && certified) {
        const auto completeSequence = prototype.withControl(certified->second);
        const auto complete = evaluate(certified->second);
        return {completeSequence, complete.second, evaluations};
    }
    return {sequence, final.second, evaluations};
}

template <physics_detail::LinearPhysicsBranch Branch,
          physics_detail::PhysicsControlSequence Sequence>
[[nodiscard]] GroundTerminalCandidate<Sequence>
prepareGroundTerminal(Branch& branch, const GroundTerminalInput& input, const Sequence& prototype) {
    const auto source = branch.linearSource();
    if (!source)
        throw physics_detail::PhysicsRolloutError{
            physics_detail::PhysicsBranchFailure::unsupportedSource, std::nullopt};
    if (!input.agent.valid() || !input.goal.finite() || !input.offset.finite()
        || !input.acceleration.finite() || !prototype.valid() || !std::isfinite(input.tolerance)
        || input.tolerance <= 0 || input.sweeps <= 0)
        throw std::invalid_argument("invalid explicit terminal continuation settings");
    return prepareGroundSequence(branch,
                                 *source,
                                 input.sequenceInput(),
                                 prototype,
                                 GroundArrivalPurpose{{input.goal, input.tolerance}});
}

template <physics_detail::LinearPhysicsBranch Branch,
          physics_detail::PhysicsControlSequence Sequence>
[[nodiscard]] GroundStoppingCandidate<Sequence>
prepareGroundStopping(Branch& branch, const GroundSequenceInput& input, const Sequence& prototype) {
    const auto source = branch.linearSource();
    if (!source)
        throw physics_detail::PhysicsRolloutError{
            physics_detail::PhysicsBranchFailure::unsupportedSource, std::nullopt};
    if (!input.agent.valid() || !input.offset.finite() || !input.acceleration.finite()
        || !prototype.valid() || input.sweeps <= 0)
        throw std::invalid_argument("invalid explicit stopping continuation settings");
    return prepareGroundSequence(branch, *source, input, prototype, GroundStoppingPurpose{});
}
} // namespace rgn::test_lab::test::ground
