#pragma once
#include <beyond_the_stars/engine/session/navigation_service.h>

#include <memory>
#include <optional>

#include <bts_editor/action_trajectory.h>

namespace bts_editor {
struct Document;
struct ActionFrame {
    beyond_the_stars::MovementCommand movement;
    std::optional<Vec3> position;
    std::optional<beyond_the_stars::MotionPlan> support;
    std::string failure;
    std::string message;
    bool landed{};
    std::optional<beyond_the_stars::NavigationDrivenState> dynamics;
    std::size_t modelSteps{};
    [[nodiscard]] std::optional<beyond_the_stars::MovementState>
    apply(const beyond_the_stars::MovementState& observed, float dt) const;
};
class ActionSession {
public:
    ActionSession(const std::shared_ptr<const beyond_the_stars::GroundNavigationProvider>& provider,
                  const Document& document,
                  const ActorDefinition& actor,
                  const BodyAudit& collision);
    bool plan(Vec3 start, Vec3 goal, const beyond_the_stars::QueryOptions& options);
    [[nodiscard]] ActionFrame step(Vec3 position, Vec3 velocity, Vec3 acceleration, float timeStep);
    [[nodiscard]] ActionFrame drive(const beyond_the_stars::NavigationDrivenForecast& observed,
                                    float dt);
    [[nodiscard]] beyond_the_stars::NavigationDrivenSchedule
    drivenSchedule(const beyond_the_stars::NavigationDrivenForecast& observed,
                   const beyond_the_stars::NavigationMotionScheduleSettings& settings,
                   std::vector<beyond_the_stars::TrajectoryConstraintStamp>* stamps = nullptr,
                   const beyond_the_stars::QueryControl& execution = {}) const;
    [[nodiscard]] std::unique_ptr<ActionSession> snapshot() const;
    /// Finish an engaged action before stopping; retain the route for resume.
    bool braking(bool value) {
        return service_.setBraking(agent_, value);
    }
    [[nodiscard]] bool canWait() const noexcept {
        return !pending_;
    }
    [[nodiscard]] ActionFrame wait(const beyond_the_stars::MovementState& observed) const;
    [[nodiscard]] beyond_the_stars::NavigationMotionSchedule
    schedule(const beyond_the_stars::MovementState& observed,
             const beyond_the_stars::NavigationMotionScheduleSettings& settings,
             std::string* diagnostic = nullptr,
             std::vector<beyond_the_stars::TrajectoryConstraintStamp>* stamps = nullptr,
             const beyond_the_stars::QueryControl& execution = {}) const;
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
    [[nodiscard]] beyond_the_stars::NavigationDrivenActionPredictor drivenPredictor() const;
    ActionSession(beyond_the_stars::NavigationService service, const ActionSession& source);
    beyond_the_stars::NavigationService service_;
    beyond_the_stars::NavigationAgentHandle agent_;
    ActorDefinition actor_;
    AgentCapabilities limits_;
    const BodyAudit& collision_;
    beyond_the_stars::PathResult route_;
    std::optional<beyond_the_stars::MotionPlan> plan_;
    std::optional<ActionTrajectory> trajectory_;
    std::shared_ptr<const std::vector<std::shared_ptr<const ActionTrajectory>>> drivenTrajectories_;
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
