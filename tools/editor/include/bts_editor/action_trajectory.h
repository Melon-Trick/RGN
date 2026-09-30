#pragma once
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <bts_editor/actors/definition.h>
#include <bts_editor/body_audit.h>

namespace bts_editor {
inline constexpr auto climbAction =
    beyond_the_stars::NavAction::fromName("beyond-the-stars.editor.climb");
inline constexpr auto ladderAction =
    beyond_the_stars::NavAction::fromName("beyond-the-stars.editor.ladder");

// Host execution geometry. Native NavigationService owns pathfinding and action lifecycle.
class ActionTrajectory {
public:
    static std::optional<ActionTrajectory>
    build(const beyond_the_stars::TransitionTraversal& action,
          Vec3 from,
          Vec3 to,
          const AgentCapabilities& limits,
          const ActorDefinition& actor,
          const BodyAudit& collision,
          std::string& failure);
    [[nodiscard]] Vec3 position(float seconds) const;
    [[nodiscard]] std::optional<beyond_the_stars::NavigationActionStep>
    advance(float elapsedSeconds, float deltaTime) const {
        return beyond_the_stars::advanceActionTrajectory(*trajectory_, elapsedSeconds, deltaTime);
    }
    [[nodiscard]] float duration() const {
        return trajectory_->duration();
    }
    [[nodiscard]] const std::vector<Vec3>& samples() const {
        return samples_;
    }

private:
    std::shared_ptr<const beyond_the_stars::NavigationActionTrajectory> trajectory_;
    std::vector<Vec3> samples_;
};
} // namespace bts_editor
