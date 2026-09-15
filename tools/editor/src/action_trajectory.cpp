#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>

#include <bts_editor/action_trajectory.h>

#include "beyond_the_stars/planning/core/navigation_domain_route.h"
#include "bts_editor/agent_capabilities.h"
#include "bts_editor/body_audit.h"
#include "bts_editor/document.h"

namespace bts_editor {
namespace {
constexpr float gravity = 9.80665F;
constexpr float sampleStep = 1.F / 120.F;
constexpr int maximumSamples = 14400;
} // namespace
Vec3 ActionTrajectory::position(float seconds) const {
    const float t = std::clamp(seconds, 0.F, duration_);
    if (t >= duration_)
        return to_;
    if (ballistic_)
        return from_ + launch_ * t + Vec3{0, 0, -.5F * gravity * t * t};
    const float distance = guideDistances_.back() * t / duration_;
    auto end = std::upper_bound(guideDistances_.begin(), guideDistances_.end(), distance);
    const auto i = static_cast<std::size_t>(end - guideDistances_.begin());
    if (i >= guide_.size())
        return to_;
    const float length = guideDistances_[i] - guideDistances_[i - 1];
    return guide_[i - 1]
           + (guide_[i] - guide_[i - 1]) * ((distance - guideDistances_[i - 1]) / length);
}
std::optional<ActionTrajectory>
ActionTrajectory::build(const beyond_the_stars::TransitionTraversal& action,
                        Vec3 from,
                        Vec3 to,
                        const AgentCapabilities& limits,
                        const ActorDefinition& actor,
                        const BodyAudit& collision,
                        std::string& failure) {
    ActionTrajectory result;
    result.from_ = from;
    result.to_ = to;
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
        result.duration_ = std::sqrt(2 * rise / gravity) + std::sqrt(2 * (apex - to.z) / gravity);
        if (result.duration_ <= 0
            || std::hypot(delta.x, delta.y) / result.duration_ > limits.jumpSpeed)
            return refuse("action_limits");
        result.launch_ = {
            delta.x / result.duration_, delta.y / result.duration_, std::sqrt(2 * gravity * rise)};
        result.ballistic_ = true;
    } else {
        const bool ladder = action.action == ladderAction;
        if ((!ladder && action.action != climbAction) || (ladder ? !limits.ladder : !limits.climb))
            return refuse("capability_denied");
        if (!ladder && std::abs(to.z - from.z) > limits.climbHeight)
            return refuse("action_limits");
        result.guide_ = action.constraint.guidePoints;
        if (result.guide_.size() < 2 || (result.guide_.front() - from).length() > .001F
            || (result.guide_.back() - to).length() > .001F)
            return refuse("action_invalid");
        result.guideDistances_.push_back(0);
        for (std::size_t i = 1; i < result.guide_.size(); ++i)
            result.guideDistances_.push_back(result.guideDistances_.back()
                                             + (result.guide_[i] - result.guide_[i - 1]).length());
        result.duration_ =
            result.guideDistances_.back() / (ladder ? limits.ladderSpeed : limits.climbSpeed);
    }
    if (!std::isfinite(result.duration_) || result.duration_ <= 0
        || result.duration_ > maximumSamples * sampleStep)
        return refuse("action_budget");
    // Preflight the arc/rail with the actual capsule/box. The runner also sweeps
    // every executed frame, including chords crossing a guided bend.
    const int steps = std::max(1, static_cast<int>(std::ceil(result.duration_ / sampleStep)));
    result.samples_.push_back(from);
    for (int i = 1; i <= steps; ++i) {
        const auto point =
            result.position(result.duration_ * static_cast<float>(i) / static_cast<float>(steps));
        if (collision.terrain(actor, result.samples_.back(), point))
            return refuse("action_obstructed");
        result.samples_.push_back(point);
    }
    return result;
}
} // namespace bts_editor
