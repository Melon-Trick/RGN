#pragma once
#include <beyond_the_stars/engine/session/navigation_service.h>

#include <memory>
#include <optional>

#include <bts_editor/action_trajectory.h>

namespace bts_editor {
struct ActionFrame {
    beyond_the_stars::MovementCommand movement;
    std::optional<Vec3> position;
    std::optional<beyond_the_stars::MotionPlan> support;
    std::string failure;
    std::string message;
    bool landed{};
};
class ActionSession {
public:
    ActionSession(const std::shared_ptr<const beyond_the_stars::GroundNavigationProvider>& provider,
                  const Document& document,
                  const ActorDefinition& actor,
                  const BodyAudit& collision);
    bool plan(Vec3 start, Vec3 goal, const beyond_the_stars::QueryOptions& options);
    [[nodiscard]] ActionFrame step(Vec3 position, Vec3 velocity, Vec3 acceleration, float timeStep);
    [[nodiscard]] const beyond_the_stars::PathResult& route() const {
        return route_;
    }
    [[nodiscard]] const std::string& failure() const {
        return failure_;
    }
    [[nodiscard]] const std::string& message() const {
        return message_;
    }
    [[nodiscard]] const std::vector<std::vector<Vec3>>& guides() const {
        return guides_;
    }
    [[nodiscard]] std::size_t completedActions() const {
        return completedActions_;
    }
    [[nodiscard]] const beyond_the_stars::MotionPlan* motionPlan() const {
        return plan_ ? &*plan_ : nullptr;
    }

private:
    beyond_the_stars::NavigationService service_;
    beyond_the_stars::NavigationAgentHandle agent_;
    ActorDefinition actor_;
    AgentCapabilities limits_;
    const BodyAudit& collision_;
    beyond_the_stars::PathResult route_;
    std::optional<beyond_the_stars::MotionPlan> plan_;
    std::optional<ActionTrajectory> trajectory_;
    std::optional<beyond_the_stars::NavigationPendingAction> pending_;
    std::vector<std::vector<Vec3>> guides_;
    Vec3 approachFrom_{};
    float elapsed_{}, approachDuration_{};
    float trajectoryElapsed_{};
    bool completed_{};
    std::size_t completedActions_{};
    std::string failure_, message_;
    std::string linkDiagnostic_;
};
} // namespace bts_editor
