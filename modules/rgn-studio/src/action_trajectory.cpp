#include <rgn/motion/actions/navigation_action_trajectory.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

#include <rgn_editor/action_trajectory.h>
#include <rgn_editor/reporting/run_failure_code.h>

#include "rgn/planning/core/navigation_domain_route.h"
#include "rgn_editor/actors/capabilities.h"
#include "rgn_editor/actors/definition.h"
#include "rgn_editor/body_audit.h"

namespace rgn_editor {
namespace {
// Pure host-envelope adapters. Inputs have already passed the common settings /
// capability checks. Unknown means success; other causes discard this private
// envelope. Native makeActionTrajectory remains the single curve implementation.
RunFailureKind ballisticEnvelope(Vec3 from,
                                 Vec3 to,
                                 const AgentCapabilities& limits,
                                 float gravity,
                                 rgn::NavigationTransitionConstraint& envelope) {
    const auto delta = to - from;
    const bool drop = delta.z < 0;
    if ((drop && !limits.drop) || (!drop && !limits.jump))
        return RunFailureKind::capabilityDenied;
    if (std::hypot(delta.x, delta.y) > limits.jumpDistance
        || (drop ? -delta.z > limits.fallDistance : delta.z > limits.jumpRise))
        return RunFailureKind::actionLimits;
    float rise = drop ? 0.F : limits.jumpRise;
    if (drop && limits.jump) {
        // A lower landing can still require a jump. A pure fall may be too
        // short to span the horizontal gap within the actor's speed limit.
        const float required = std::hypot(delta.x, delta.y) / limits.jumpSpeed;
        const float falling = std::sqrt(-2 * delta.z / gravity);
        if (required > falling) {
            const float upward = (delta.z + .5F * gravity * required * required) / required;
            rise = upward * upward / (2 * gravity);
            if (rise > limits.jumpRise)
                return RunFailureKind::actionLimits;
            // Use the configured jump envelope, then validate its complete body sweep.
            rise = limits.jumpRise;
        }
    }
    const float apex = from.z + rise;
    if (apex < to.z)
        return RunFailureKind::actionLimits;
    envelope.duration = std::sqrt(2 * rise / gravity) + std::sqrt(2 * (apex - to.z) / gravity);
    if (envelope.duration <= 0
        || std::hypot(delta.x, delta.y) / envelope.duration > limits.jumpSpeed)
        return RunFailureKind::actionLimits;
    const Vec3 launch{
        delta.x / envelope.duration, delta.y / envelope.duration, std::sqrt(2 * gravity * rise)};
    envelope.motion = rgn::NavigationTransitionMotion::ballistic;
    envelope.gravity = {0, 0, -gravity};
    envelope.entryDirection = launch.normalized();
    envelope.maximumSpeed = std::nextafter(launch.length(), std::numeric_limits<float>::infinity());
    return RunFailureKind::unknown;
}
RunFailureKind guidedEnvelope(const rgn::TransitionTraversal& action,
                              Vec3 from,
                              Vec3 to,
                              const AgentCapabilities& limits,
                              rgn::NavigationTransitionConstraint& envelope) {
    const bool ladder = action.action == ladderAction;
    if ((!ladder && action.action != climbAction) || (ladder ? !limits.ladder : !limits.climb))
        return RunFailureKind::capabilityDenied;
    if (!ladder && std::abs(to.z - from.z) > limits.climbHeight)
        return RunFailureKind::actionLimits;
    envelope = action.constraint;
    envelope.motion = rgn::NavigationTransitionMotion::guided;
    envelope.duration = 0;
    envelope.maximumSpeed = ladder ? limits.ladderSpeed : limits.climbSpeed;
    return RunFailureKind::unknown;
}
} // namespace
Vec3 ActionTrajectory::position(float seconds) const {
    return trajectory_->sample(std::clamp(seconds, 0.F, duration()))->position;
}
std::optional<ActionTrajectory> ActionTrajectory::build(const rgn::TransitionTraversal& action,
                                                        Vec3 from,
                                                        Vec3 to,
                                                        const AgentCapabilities& limits,
                                                        const ActorDefinition& actor,
                                                        const BodyAudit& collision,
                                                        RunFailureKind& failure) {
    ActionTrajectory result;
    failure = RunFailureKind::unknown;
    rgn::NavigationTransitionConstraint envelope;
    const auto refuse = [&](RunFailureKind code) -> std::optional<ActionTrajectory> {
        failure = code;
        return {};
    };
    const auto& settings = actor.actionSettings;
    if (!from.finite() || !to.finite() || !limits.valid() || !settings.valid())
        return refuse(RunFailureKind::actionInvalid);
    if (settings.maximumActionPoints < 2)
        return refuse(RunFailureKind::actionBudget);
    failure = action.providerLink
                  ? ballisticEnvelope(from, to, limits, settings.gravityAcceleration, envelope)
                  : guidedEnvelope(action, from, to, limits, envelope);
    if (failure != RunFailureKind::unknown)
        return {};
    if (envelope.guidePoints.size() > settings.maximumActionPoints)
        return refuse(RunFailureKind::actionBudget);
    result.trajectory_ =
        rgn::makeActionTrajectory(from, to, envelope, settings.maximumActionPoints);
    if (!result.trajectory_)
        return refuse(RunFailureKind::actionInvalid);
    const float requested = std::ceil(result.duration() / settings.sampleSeconds);
    if (!std::isfinite(requested)
        || requested > static_cast<float>(settings.maximumActionPoints - 1))
        return refuse(RunFailureKind::actionBudget);
    // Preflight the arc/rail with the actual capsule/box. The runner also sweeps
    // every executed frame, including chords crossing a guided bend.
    // maximumActionPoints fits vector<Vec3>::max_size(), so even its rounded float
    // bound remains below size_t's conversion limit. Recheck the exact count after
    // conversion; the initial sample consumes one slot. No sampling check is skipped.
    const auto steps = std::max(std::size_t{1}, static_cast<std::size_t>(requested));
    if (steps >= settings.maximumActionPoints)
        return refuse(RunFailureKind::actionBudget);
    result.samples_.push_back(from);
    for (std::size_t i = 1; i <= steps; ++i) {
        const auto point =
            result.position(result.duration() * static_cast<float>(i) / static_cast<float>(steps));
        if (collision.terrain(actor, result.samples_.back(), point))
            return refuse(RunFailureKind::actionObstructed);
        result.samples_.push_back(point);
    }
    return result;
}
} // namespace rgn_editor
