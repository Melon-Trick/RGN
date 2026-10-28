#pragma once
#include <rgn/motion/actions/navigation_action_trajectory.h>
#include <rgn/planning/core/navigation_domain_route.h>

#include <memory>
#include <optional>
#include <vector>

#include <rgn_editor/actors/definition.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/reporting/run_failure_code.h>

namespace rgn_editor {
inline constexpr auto climbAction = rgn::NavAction::fromName("rgn.editor.climb");
inline constexpr auto ladderAction = rgn::NavAction::fromName("rgn.editor.ladder");

// Host execution geometry. Native NavigationService owns pathfinding and action lifecycle.
class ActionTrajectory {
public:
    static std::optional<ActionTrajectory> build(const rgn::TransitionTraversal& action,
                                                 Vec3 from,
                                                 Vec3 to,
                                                 const AgentCapabilities& limits,
                                                 const ActorDefinition& actor,
                                                 const BodyAudit& collision,
                                                 RunFailureKind& failure);
    [[nodiscard]] Vec3 position(float seconds) const;
    [[nodiscard]] std::optional<rgn::NavigationActionStep> advance(float elapsedSeconds,
                                                                   float deltaTime) const {
        return rgn::advanceActionTrajectory(*trajectory_, elapsedSeconds, deltaTime);
    }
    [[nodiscard]] float duration() const {
        return trajectory_->duration();
    }
    [[nodiscard]] const std::vector<Vec3>& samples() const {
        return samples_;
    }

private:
    std::shared_ptr<const rgn::NavigationActionTrajectory> trajectory_;
    std::vector<Vec3> samples_;
};
} // namespace rgn_editor
