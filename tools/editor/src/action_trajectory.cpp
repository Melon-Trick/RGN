#include <rgn/motion/actions/navigation_action_trajectory.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <string>

#include <rgn_editor/action_trajectory.h>

#include "rgn/planning/core/navigation_domain_route.h"
#include "rgn_editor/actors/capabilities.h"
#include "rgn_editor/actors/definition.h"
#include "rgn_editor/body_audit.h"

namespace rgn_editor {
namespace {
constexpr float gravity = 9.80665F;
constexpr float sampleStep = 1.F / 120.F;
constexpr int maximumSamples = 14400;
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
                                                        std::string& failure) {
    ActionTrajectory result;
    rgn::NavigationTransitionConstraint envelope;
    const auto refuse = [&](const char* code) -> std::optional<ActionTrajectory> {
        failure = code;
        return {};
    };
    if (!from.finite() || !to.finite() || !limits.valid())
        return refuse("action_invalid");
    if (action.providerLink) {
        const auto delta = to - from;
        const bool drop = delta.z < 0;
        if ((drop && !limits.drop) || (!drop && !limits.jump))
            return refuse("capability_denied");
        if (std::hypot(delta.x, delta.y) > limits.jumpDistance
            || (drop ? -delta.z > limits.fallDistance : delta.z > limits.jumpRise))
            return refuse("action_limits");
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
                    return refuse("action_limits");
                // Use the configured jump envelope, then validate its complete body sweep.
                rise = limits.jumpRise;
            }
        }
        const float apex = from.z + rise;
        if (apex < to.z)
            return refuse("action_limits");
        envelope.duration = std::sqrt(2 * rise / gravity) + std::sqrt(2 * (apex - to.z) / gravity);
        if (envelope.duration <= 0
            || std::hypot(delta.x, delta.y) / envelope.duration > limits.jumpSpeed)
            return refuse("action_limits");
        const Vec3 launch{delta.x / envelope.duration,
                          delta.y / envelope.duration,
                          std::sqrt(2 * gravity * rise)};
        envelope.motion = rgn::NavigationTransitionMotion::ballistic;
        envelope.gravity = {0, 0, -gravity};
        envelope.entryDirection = launch.normalized();
        envelope.maximumSpeed =
            std::nextafter(launch.length(), std::numeric_limits<float>::infinity());
    } else {
        const bool ladder = action.action == ladderAction;
        if ((!ladder && action.action != climbAction) || (ladder ? !limits.ladder : !limits.climb))
            return refuse("capability_denied");
        if (!ladder && std::abs(to.z - from.z) > limits.climbHeight)
            return refuse("action_limits");
        envelope = action.constraint;
        envelope.motion = rgn::NavigationTransitionMotion::guided;
        envelope.duration = 0;
        envelope.maximumSpeed = ladder ? limits.ladderSpeed : limits.climbSpeed;
    }
    result.trajectory_ = rgn::makeActionTrajectory(from, to, envelope, maximumSamples + 1);
    if (!result.trajectory_)
        return refuse("action_invalid");
    if (result.duration() > maximumSamples * sampleStep)
        return refuse("action_budget");
    // Preflight the arc/rail with the actual capsule/box. The runner also sweeps
    // every executed frame, including chords crossing a guided bend.
    const int steps = std::max(1, static_cast<int>(std::ceil(result.duration() / sampleStep)));
    result.samples_.push_back(from);
    for (int i = 1; i <= steps; ++i) {
        const auto point =
            result.position(result.duration() * static_cast<float>(i) / static_cast<float>(steps));
        if (collision.terrain(actor, result.samples_.back(), point))
            return refuse("action_obstructed");
        result.samples_.push_back(point);
    }
    return result;
}
} // namespace rgn_editor
