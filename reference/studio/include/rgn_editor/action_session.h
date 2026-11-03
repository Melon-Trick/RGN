#pragma once
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/planning/core/navigation_domain_transition.h>

#include <memory>
#include <optional>

#include <rgn_editor/action_trajectory.h>
#include <rgn_editor/reporting/run_failure_code.h>

namespace rgn_editor {
struct Document;
struct SceneObject;
struct ActionFrame {
    rgn::MovementCommand movement;
    std::optional<Vec3> position;
    std::optional<rgn::MotionPlan> support;
    std::string failure;
    std::string message;
    bool landed{};
    std::optional<rgn::NavigationDrivenState> dynamics;
    std::size_t modelSteps{};
    std::optional<rgn::NavigationDrivenStepReceipt> receipt{};
    [[nodiscard]] std::optional<rgn::MovementState> apply(const rgn::MovementState& observed,
                                                          float dt) const;
};
class ActionSession {
public:
    ActionSession(const std::shared_ptr<const rgn::GroundNavigationProvider>& provider,
                  const Document& document,
                  const ActorDefinition& actor,
                  const BodyAudit& collision);
    bool plan(Vec3 start, Vec3 goal, const rgn::QueryOptions& options);
    [[nodiscard]] ActionFrame step(Vec3 position, Vec3 velocity, Vec3 acceleration, float timeStep);
    [[nodiscard]] ActionFrame drive(const rgn::NavigationDrivenForecast& observed, float dt);
    [[nodiscard]] rgn::NavigationDrivenSchedule
    drivenSchedule(const rgn::NavigationDrivenForecast& observed,
                   const rgn::NavigationMotionScheduleSettings& settings,
                   std::vector<rgn::TrajectoryConstraintStamp>* stamps = nullptr,
                   const rgn::QueryControl& execution = {}) const;
    [[nodiscard]] std::unique_ptr<ActionSession> snapshot() const;
    /// Finish an engaged action before stopping; retain the route for resume.
    bool braking(bool value) {
        return service_.setBraking(agent_, value);
    }
    [[nodiscard]] bool canWait() const noexcept {
        return !pending_;
    }
    [[nodiscard]] ActionFrame wait(const rgn::MovementState& observed) const;
    [[nodiscard]] rgn::NavigationMotionSchedule
    schedule(const rgn::MovementState& observed,
             const rgn::NavigationMotionScheduleSettings& settings,
             std::string* diagnostic = nullptr,
             std::vector<rgn::TrajectoryConstraintStamp>* stamps = nullptr,
             const rgn::QueryControl& execution = {}) const;
    [[nodiscard]] const rgn::PathResult& route() const {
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
    [[nodiscard]] const rgn::MotionPlan* motionPlan() const {
        return plan_ ? &*plan_ : nullptr;
    }

private:
    // Catalog preparation is private: every offered direction is preflighted;
    // resource refusal is retained as a typed cause before any route publication.
    void offerAuthoredLink(const Document& document,
                           const rgn::GroundNavigationProvider& provider,
                           rgn::NavProviderId id,
                           const SceneObject& object);
    void offerDirections(rgn::NavDomainTransition& transition, const std::string& name);
    [[nodiscard]] rgn::NavigationDrivenActionPredictor drivenPredictor() const;
    ActionSession(rgn::NavigationService service, const ActionSession& source);
    rgn::NavigationService service_;
    rgn::NavigationAgentHandle agent_;
    ActorDefinition actor_;
    AgentCapabilities limits_;
    const BodyAudit& collision_;
    rgn::PathResult route_;
    std::optional<rgn::MotionPlan> plan_;
    std::optional<ActionTrajectory> trajectory_;
    std::shared_ptr<const std::vector<std::shared_ptr<const ActionTrajectory>>> drivenTrajectories_;
    std::optional<rgn::NavigationPendingAction> pending_;
    std::vector<std::vector<Vec3>> guides_;
    Vec3 approachFrom_{};
    float elapsed_{}, approachDuration_{};
    float trajectoryElapsed_{};
    bool completed_{};
    std::size_t completedActions_{};
    std::string failure_, message_;
    std::string linkDiagnostic_;
    RunFailureKind preparationFailure_{RunFailureKind::unknown};
};
} // namespace rgn_editor
