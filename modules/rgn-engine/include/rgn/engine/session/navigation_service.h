#pragma once
#include <rgn/engine/agents/navigation_observation_settings.h>
#include <rgn/engine/diagnostics/navigation_diagnostics.h>
#include <rgn/framework/registry/generational_handle.h>
#include <rgn/motion/actions/navigation_action_prediction.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_moving_formation.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_transform.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_domain_transition.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_domain_routes.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>
#include <rgn/planning/multi_domain/navigation_transition_generator.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace rgn {

class INavigationProvider;
class Volume;
class TrajectoryConstraint;
class RetainedMemoryBudget;
namespace engine_detail {
struct ServicePlanning;
struct RegionPublication;
struct ServiceUpdate;
} // namespace engine_detail

struct NavigationServiceAgentTag;
/// Stable, stale-safe identity of an agent owned by NavigationService.
using NavigationAgentHandle = GenerationalHandle<NavigationServiceAgentTag>;

/// Product-level configuration for the complete provider/agent runtime.
struct NavigationServiceSettings {
    NavigationTransitionGenerationSettings automaticTransitions;
    std::size_t maximumDiagnosticRecords{
        configuration::defaults::runtime::engine::maximumDiagnosticRecords};

    NavigationServiceSettings() = default;
    [[nodiscard]] bool valid() const noexcept;
};

/// Per-request pathfinding and high-level topology policy.
struct NavigationServiceRequestSettings {
    QueryOptions pathfinding{};
    MultiDomainSettings routing{};

    [[nodiscard]] bool valid() const noexcept {
        return pathfinding.valid() && routing.valid();
    }
};

/// Agent lifecycle owned by NavigationService.
enum class NavigationServiceState {
    idle,
    followingPath,
    executingTransition,
    succeeded,
    failed,
    cancelled,
};

/// One-frame product output. The host applies movement or observes the active semantic transition.
struct NavigationServiceOutput {
    NavigationAgentHandle agent;
    NavigationMoveRequestId request{};
    NavigationServiceState state{NavigationServiceState::idle};
    MovementCommand movement{};
    NavigationProgressSnapshot progress{};
    std::optional<TransitionTraversal> transition;
    PathStatus pathStatus{PathStatus::invalidRequest};
    Vec3 destination{};
    std::size_t segmentIndex{};
    std::size_t segmentCount{};
    std::string message;
    bool replanRequired{};
    /// Actual integrated proposal, present only for a model-driven update.
    std::optional<NavigationDrivenMovement> driven = std::nullopt;
};

/// Retained synchronized group. Copies refer to the same execution cursor.
/// A host applies every returned next state together; rejected proposals move no cursor.
class NavigationServiceMovingFormation final {
public:
    NavigationServiceMovingFormation() = default;
    [[nodiscard]] const NavigationMovingFormationResult& timeline() const noexcept;
    [[nodiscard]] std::size_t point() const noexcept;

private:
    friend class NavigationService;
    struct Implementation;
    std::shared_ptr<Implementation> implementation_;
    NavigationMovingFormationResult failure_;
};

/// Owning composition root for providers, multi-domain routes, agents, actions and diagnostics.
///
/// NavigationService is intentionally single-owner: call mutation, navigate() and update() from
/// one gameplay thread. cancel() is the sole operation that may also be called from a second thread
/// while navigate() is planning; the agent and service must remain alive until navigate() returns.
/// Providers remain immutable/query-safe and may perform their own concurrent work internally. The
/// host only supplies world providers and semantic action handlers; topology, capability filtering,
/// path following and transition sequencing are assembled by the service.
class NavigationService final {
public:
    explicit NavigationService(NavigationServiceSettings settings = {},
                               std::shared_ptr<RetainedMemoryBudget> retainedBudget = {});
    ~NavigationService();
    NavigationService(const NavigationService&) = delete;
    NavigationService& operator=(const NavigationService&) = delete;
    NavigationService(NavigationService&&) noexcept;
    NavigationService& operator=(NavigationService&&) noexcept;

    [[nodiscard]] bool valid() const noexcept;

    /// Isolated playback of an existing external-only agent, preserving its handle, controller,
    /// action clock and queued acknowledgement. No planning or live callback is performed.
    /// Reservations are detached: the copy predicts proposals before admission. Provider payloads
    /// are retained at capture; the source must revalidate its route before publishing a forecast.
    /// Serialize capture with all service mutations. Returns null for callback-backed registries,
    /// stale routes and non-executable states. Snapshot values allocate caller-owned storage.
    [[nodiscard]] std::unique_ptr<NavigationService>
    snapshotPlayback(NavigationAgentHandle handle) const;

    [[nodiscard]] std::optional<NavProviderId>
    registerProvider(std::shared_ptr<const INavigationProvider> provider);
    bool replaceProvider(NavProviderId provider,
                         std::shared_ptr<const INavigationProvider> replacement);
    [[nodiscard]] std::optional<NavProviderId> registerVolume(std::shared_ptr<const Volume> volume);
    bool unregisterProvider(NavProviderId provider);
    [[nodiscard]] std::optional<NavTransitionId> addTransition(NavDomainTransition transition);
    /// Synchronously validates a guided rail against a borrowed collision snapshot before publish.
    [[nodiscard]] std::optional<NavTransitionId> addGuidedTransition(
        NavDomainTransition transition, const TrajectoryConstraint& collision, float agentRadius);
    bool updateTransition(NavDomainTransition transition);
    bool removeTransition(NavTransitionId transition);

    [[nodiscard]] std::optional<NavigationAgentHandle>
    registerAgent(NavigationAgentProfile profile,
                  const MovementControllerSettings& movementSettings = {},
                  NavigationObservationSettings observation = {});
    bool unregisterAgent(NavigationAgentHandle agent);
    /// Retain a shared goal-routing context for subsequent queries and replans. Null detaches.
    bool setRetainedRouting(NavigationAgentHandle agent,
                            std::shared_ptr<NavigationDomainRoutes> routing);

    /// Attach/detach the execution gate. Refusal preserves the previous binding. Passing an
    /// empty optional detaches explicitly; cancellation never releases occupied reservations.
    bool setReservationExecution(NavigationAgentHandle agent,
                                 std::optional<NavigationReservationExecution> execution);
    [[nodiscard]] std::optional<NavigationReservationConflict>
    reservationExecutionStatus(NavigationAgentHandle agent) const;
    [[nodiscard]] NavigationMotionSchedule
    reservationTrajectory(NavigationAgentHandle handle,
                          const MovementState& initial,
                          const NavigationMotionScheduleSettings& settings = {}) const;
    /// Pure complete-route preview on an isolated cursor; action collision/contact use the host
    /// predictor. The live request, execution clock and reservations remain unchanged.
    [[nodiscard]] NavigationMotionSchedule
    playbackSchedule(NavigationAgentHandle handle,
                     const MovementState& initial,
                     const NavigationMotionScheduleSettings& settings,
                     const NavigationActionPredictor& actions = {}) const;
    /// Atomic recovery of an observed group already attached to this table. Explicitly refused
    /// movements may resume only after every replacement schedule has been admitted.
    [[nodiscard]] NavigationReservationRecovery recoverReservations(
        NavigationReservations& table,
        std::span<const NavigationReservationObservation<NavigationAgentHandle>> observations,
        const NavigationReservationRecoverySettings& settings = {});

    /// Replaces schedules atomically for already bound, action-free provider routes. The guide
    /// is certified against every retained support. Individual update/drive are then gated.
    [[nodiscard]] NavigationServiceMovingFormation prepareMovingFormation(
        NavigationReservations& table,
        std::span<const NavigationReservationObservation<NavigationAgentHandle>> observations,
        std::span<const NavigationTransform> guide,
        const NavigationMovingFormationSettings& settings = {},
        const QueryControl& execution = {});
    /// Advances the common cursor only after every member, world publication, physical limit and
    /// reservation has accepted the exact next state. Apply all next states atomically in the host.
    [[nodiscard]] NavigationMovingFormationStep updateMovingFormation(
        NavigationServiceMovingFormation& formation,
        std::span<const NavigationReservationObservation<NavigationAgentHandle>> observations,
        const QueryControl& execution = {});

    bool registerActionHandler(NavAction action, NavigationActionRegistration registration);
    bool registerTransitionHandler(NavTransitionId transition,
                                   NavigationActionRegistration registration);
    bool unregisterActionHandler(NavAction action);
    bool unregisterTransitionHandler(NavTransitionId transition);
    bool registerProviderLinkHandler(NavDomain domain, NavigationActionRegistration registration);
    bool unregisterProviderLinkHandler(NavDomain domain);

    /// Plans immediately and installs the first provider segment for path following.
    /// Input preparation may throw without replacing the previous request. After acceptance,
    /// search/fitting exceptions become terminal status results; diagnostic text is best effort.
    [[nodiscard]] std::optional<NavigationMoveRequestId>
    navigate(NavigationAgentHandle agent,
             Vec3 currentPosition,
             Vec3 destination,
             NavigationServiceRequestSettings settings = {});
    /// Stop/resume an unreserved live route without discarding its cursor. An engaged action
    /// completes under its host executor before braking on the next segment. Reserved agents
    /// must use recoverReservations(..., settings.brake()) for atomic occupancy admission.
    bool setBraking(NavigationAgentHandle agent, bool braking);
    bool cancel(NavigationAgentHandle agent);
    void cancelAll();

    /// Advances path following or the active semantic transition for one agent.
    [[nodiscard]] NavigationServiceOutput
    update(NavigationAgentHandle agent, const MovementState& state, float deltaTime);
    /// Follow the ordinary agent lifecycle using the complete physical observation and model.
    /// No host body is mutated. Apply frame.driven only after host collision acceptance.
    [[nodiscard]] NavigationServiceOutput
    drive(NavigationAgentHandle agent, const NavigationDrivenForecast& observed, float deltaTime);
    /// Same admitted step, with per-call facts under NavigationDrivenStepReceipt's contract.
    /// Clear receipt before validation/callbacks; refusal/exception leaves it absent.
    [[nodiscard]] NavigationServiceOutput
    drive(NavigationAgentHandle agent,
          const NavigationDrivenForecast& observed,
          float deltaTime,
          std::optional<NavigationDrivenStepReceipt>& receipt);
    [[nodiscard]] NavigationDrivenSchedule
    drivenReservationTrajectory(NavigationAgentHandle handle,
                                const NavigationDrivenForecast& observed,
                                const NavigationMotionScheduleSettings& settings = {},
                                std::vector<TrajectoryConstraintStamp>* stamps = nullptr) const;
    [[nodiscard]] NavigationDrivenSchedule
    drivenReservationTrajectory(NavigationAgentHandle handle,
                                const NavigationDrivenForecast& observed,
                                const NavigationMotionScheduleSettings& settings,
                                std::vector<TrajectoryConstraintStamp>* stamps,
                                const QueryControl& execution) const;
    [[nodiscard]] NavigationServiceOutput status(NavigationAgentHandle agent) const;
    /// Execute one pure host proposal for the current external action. Identity, occupancy and
    /// clock admission precede lifecycle advancement; rejected proposals preserve the action.
    /// Apply proposed only when movement.valid. Contact/terrain remain host responsibilities.
    /// Ordinary update() does not advance a reserved external action without this proposal.
    [[nodiscard]] NavigationServiceOutput updateAction(NavigationAgentHandle agent,
                                                       NavigationActionExecutionId execution,
                                                       NavigationMoveRequestId request,
                                                       const MovementState& observed,
                                                       const MovementState& proposed,
                                                       float deltaTime);

    /// External action awaiting host execution. Repeated polls do not advance it.
    [[nodiscard]] std::optional<NavigationPendingAction>
    pendingAction(NavigationAgentHandle agent) const;
    /// Acknowledges exactly one execution of this agent/request. Landing is checked next update.
    bool completeAction(NavigationAgentHandle agent,
                        NavigationActionExecutionId execution,
                        NavigationMoveRequestId request,
                        NavigationActionStatus outcome);
    [[nodiscard]] std::optional<MultiDomainPathResult> route(NavigationAgentHandle agent) const;
    /// Shared immutable plan of the complete provider route; segment certificates remain explicit.
    [[nodiscard]] std::optional<MotionPlan> motionPlan(NavigationAgentHandle agent) const;

    [[nodiscard]] std::size_t providerCount() const;
    [[nodiscard]] std::size_t agentCount() const noexcept;
    [[nodiscard]] NavigationTransitionGenerationReport automaticTransitionReport() const;
    [[nodiscard]] std::vector<NavigationLogRecord> diagnostics() const;
    void clearDiagnostics() noexcept;

private:
    /// Optional synchronous receipt of the owner that prepared the physical proposal.
    /// It is independent of final lifecycle cursor, completion status and model work.
    [[nodiscard]] NavigationServiceOutput
    driveImpl(NavigationAgentHandle agent,
              const NavigationDrivenForecast& observed,
              float deltaTime,
              std::optional<NavigationDrivenStepReceipt>* drivenReceipt);
    [[nodiscard]] NavigationServiceOutput
    updateImpl(NavigationAgentHandle agent,
               const MovementState& state,
               float deltaTime,
               const NavigationDrivenForecast* dynamics,
               const MovementState* actionProposal = nullptr,
               std::optional<NavigationDrivenStepReceipt>* drivenReceipt = nullptr);
    friend struct engine_detail::ServicePlanning;
    friend struct engine_detail::RegionPublication;
    friend struct engine_detail::ServiceUpdate;
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace rgn
