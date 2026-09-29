#pragma once
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <chrono>
#include <future>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <bts_editor/action_session.h>
#include <bts_editor/body_audit.h>
#include <bts_editor/document.h>
#include <bts_editor/motion_preview.h>
#include <bts_editor/retained_routing.h>
#include <bts_editor/run_report.h>
#include <bts_editor/run_timeline.h>
#include <bts_editor/runner/frame_publication.h>
#include <bts_editor/runner/intent_step.h>
#include <bts_editor/runner_continuation.h>

namespace bts_editor {
struct BuildMetrics {
    double groundMs{}, volumeMs{}, agentGroundMs{}, debugMs{}, collisionMs{}, planningMs{};
    beyond_the_stars::GroundBuildTimings groundStages;
};
struct ActorState {
    std::shared_ptr<RetainedActorRouting> retainedRouting;
    beyond_the_stars::NavigationIncrementalInfo retainedInfo;
    std::uint64_t formationSlot{};
    beyond_the_stars::NavigationTrafficResult trafficResult;
    double nextTrafficCheck{}, lastTrafficSwitch{-std::numeric_limits<double>::infinity()};
    double trafficMs{};
    std::size_t trafficChecks{}, trafficSwitches{};
    std::optional<beyond_the_stars::NavigationReservationExecution> reservation;
    std::vector<beyond_the_stars::NavigationTimedPoint> reservedPoints;
    beyond_the_stars::NavigationReservationConflict reservationResult;
    double actionReservationStart{};
    std::shared_ptr<const beyond_the_stars::GroundNavigationProvider> groundProvider;
    std::unique_ptr<ActionSession> actions;
    std::optional<Vec3> actionPosition;
    std::optional<beyond_the_stars::MovementState> actionState;
    std::optional<beyond_the_stars::MotionPlan> actionSupport;
    bool landed{};
    beyond_the_stars::NavigationSupportState physicalSupport{
        beyond_the_stars::NavigationSupportState::unknown};
    std::shared_ptr<const beyond_the_stars::INavigationMotionModel> model;
    DynamicsFrame dynamics;
    std::optional<DynamicsFrame> proposedDynamics;
    std::string planningFailure;
    beyond_the_stars::AgentId avoidanceId{};
    beyond_the_stars::PathResult route;
    std::optional<beyond_the_stars::QueryPathPolicy> effectiveQuery;
    std::shared_ptr<const MotionPreview> preview;
    beyond_the_stars::MovementController controller;
    Vec3 position{}, velocity{}, acceleration{}, preferred{};
    beyond_the_stars::MovementCommand movement;
    Vec3 avoidanceOffset{};
    std::vector<Vec3> trail;
    std::vector<Vec3> targets;
    std::size_t targetIndex{}, completedLegs{}, completedCycles{};
    std::size_t previousActions{};
    float waitRemaining{};
    bool runnable{}, arrived{}, parked{};
    std::string status;
    double queryMs{};
    std::uint64_t routeRevision{};
    [[nodiscard]] beyond_the_stars::NavigationMotionSchedule
    reservationSchedule(const ActorDefinition& definition,
                        const beyond_the_stars::NavigationMotionScheduleSettings& settings,
                        std::string* diagnostic = nullptr,
                        std::vector<beyond_the_stars::TrajectoryConstraintStamp>* stamps = nullptr,
                        const beyond_the_stars::QueryControl& execution = {}) const;
    [[nodiscard]] bool reservationCanWait(const ActorDefinition& definition) const;
    [[nodiscard]] beyond_the_stars::MovementState observedMovement() const {
        beyond_the_stars::MovementState state{position, velocity, acceleration};
        if (model || reservation) {
            state.forward = dynamics.motion.state.transform.forward;
            state.up = dynamics.motion.state.transform.up;
            state.support = physicalSupport;
        }
        return state;
    }
    [[nodiscard]] beyond_the_stars::NavigationDrivenForecast
    drivenForecast(const ActorDefinition& definition) const {
        beyond_the_stars::NavigationDrivenForecast result;
        result.model = model;
        result.settings.actuators(definition.dynamics.driver)
            .medium(definition.dynamics.environment)
            .parking();
        result.observed.motion = dynamics.motion;
        result.observed.control = dynamics.control;
        result.observed.observedAcceleration = acceleration;
        result.observed.support = physicalSupport;
        return result;
    }
};
class Runner {
public:
    explicit Runner(std::shared_ptr<beyond_the_stars::NavigationMotionModelRegistry> models =
                        std::make_shared<beyond_the_stars::NavigationMotionModelRegistry>())
        : models_(std::move(models)) {}
    [[nodiscard]] const auto& motionModels() const {
        return models_;
    }
    static constexpr float timeStep = 1.F / 60.F;
    bool rebuild(const Document& document,
                 const RunnerContinuation* continuation = nullptr,
                 const RunnerRoutingCache* routing = nullptr);
    [[nodiscard]] RunnerRoutingCache routingCache() const;
    bool reset(const Document& document);
    /// Continuous actors with complete observations; the worker validates geometry before
    /// publication.
    [[nodiscard]] std::optional<RunnerContinuation> continuation() const;
    bool step(const Document& document);
    /// GUI forecasts run on an isolated worker; headless defaults to synchronous execution.
    void asynchronousTraffic(bool enabled) noexcept {
        asynchronousTraffic_ = enabled;
    }
    void asynchronousIntents(bool enabled) noexcept {
        asynchronousIntents_ = enabled;
    }
    [[nodiscard]] bool intentBusy() const noexcept {
        return intentStep_ != nullptr;
    }
    void cancelIntentStep() noexcept;
    [[nodiscard]] bool trafficBusy() const noexcept {
        return trafficWork_.valid();
    }
    /// Uses the simulation fixed step for both physical schedules. The interval/cooldown apply
    /// to automatic and explicit requests alike. Returns false when deferred or unavailable.
    bool reconsiderReservedTraffic(const Document& document, bool asynchronous = false);
    /// Publishes only when revision and simulated time still match the captured group.
    bool finishReservedTraffic(const Document& document, bool wait = false);
    /// Queue a group preview at the next fixed-step boundary, without editing the scene.
    void requestReservationRecovery(bool braking = false) noexcept {
        reservationRecoveryRequested_ = true;
        reservationBrakeRequested_ = braking;
    }
    [[nodiscard]] bool current(const Document& document) const;
    [[nodiscard]] const RunReport& report() const {
        return report_;
    }
    [[nodiscard]] const RunTimeline& timeline() const {
        return timeline_;
    }
    [[nodiscard]] bool reportCurrent(const Document& document) const {
        return reportRevision_ == document.revision;
    }
    void finishReport() {
        report_.stopped = true;
    }
    [[nodiscard]] const std::vector<ActorState>& actors() const {
        return actors_;
    }
    [[nodiscard]] const beyond_the_stars::GroundDebugSnapshot& groundDebug(int actor = 0) const;
    [[nodiscard]] const std::shared_ptr<beyond_the_stars::Volume>& volume() const {
        return volume_;
    }
    [[nodiscard]] const beyond_the_stars::NavigationInspection& inspection(int actor = 0) const;
    [[nodiscard]] std::vector<const beyond_the_stars::NavigationInspection*> inspections() const;
    [[nodiscard]] beyond_the_stars::QueryCapabilities queryCapabilities(std::size_t actor) const;
    beyond_the_stars::NavigationReservationRouteCatalogResult reservationCatalog;
    double buildMs{}, stepMs{}, seconds{};
    double formationMs{};
    beyond_the_stars::NavigationMovingFormationResult movingFormationResult;
    beyond_the_stars::NavigationFormationResult formationResult;
    std::vector<beyond_the_stars::NavigationFormationSlot> formationTargets;
    std::vector<double> formationCosts;
    std::vector<std::uint64_t> formationAgents;
    std::uint64_t formationFailedAgent{}, formationFailedSlot{};
    std::size_t formationForecastSteps{};
    BuildMetrics buildMetrics;
    [[nodiscard]] const std::shared_ptr<beyond_the_stars::RetainedMemoryBudget>&
    routingBudget() const {
        return routingBudget_;
    }
    [[nodiscard]] std::vector<beyond_the_stars::NavigationCongestionObservation>
    trafficObservations() const {
        return traffic_ ? traffic_->observations()
                        : std::vector<beyond_the_stars::NavigationCongestionObservation>{};
    }
    std::size_t trafficCollections{};
    std::size_t reservationRecoveryAttempts{}, reservationRecoverySuccesses{};
    double reservationRecoveryMs{}, reservationRecoverySeconds{};
    bool reservationRecoveryBraking{};
    float minimumSeparation{std::numeric_limits<float>::infinity()};
    std::size_t blockedSteps{};
    std::string message;

private:
    friend struct RunnerIntentPreparation;
    bool observeAvoidanceActors(const Document&);
    bool collectAvoidanceIntents(const Document&);
    std::size_t movingFormationPoint_{};
    std::optional<beyond_the_stars::RetainedMemoryBudget::Reservation> movingFormationStorage_;
    std::vector<beyond_the_stars::NavigationMovingFormationAgent> movingFormationMembers_;
    bool prepareMovingFormation(const Document& document);
    bool stepMovingFormation(const Document& document);
    bool stepAvoidance(const Document& document);
    bool acceptIntentStep(const beyond_the_stars::AvoidanceIntentResult&);
    bool finishActorFrame(const Document&, std::chrono::steady_clock::time_point);
    std::vector<beyond_the_stars::AvoidanceMotionIntent> avoidanceIntents_;
    std::unique_ptr<beyond_the_stars::NavigationFormation> formationMatching_;
    std::size_t formationEvaluationOffset_{};
    bool nextFormation(const Document& document);
    bool applyFormation(const Document& document);
    struct TrafficWork;
    std::future<std::shared_ptr<TrafficWork>> trafficWork_;
    bool asynchronousTraffic_{};
    double nextGroupTrafficCheck_{},
        lastGroupTrafficSwitch_{-std::numeric_limits<double>::infinity()};
    bool prepareFormation(const Document& document);
    std::string actorConfiguration_;
    bool continuationSupported_{};
    RunnerRoutingCache routingSeeds_;
    std::shared_ptr<beyond_the_stars::RetainedMemoryBudget> routingBudget_;
    bool rebuildPrepared(const Document& document, const RunnerContinuation* continuation);
    bool reset(const Document& document, const RunnerContinuation* continuation);
    std::shared_ptr<beyond_the_stars::NavigationReservations> reservations_;
    bool reservationRecoveryRequested_{};
    bool reservationBrakeRequested_{};
    bool reservationResumePending_{};
    bool prepareReservationCatalog(const Document& document);
    bool prepareReservations(const Document& document, bool continuation = false);
    bool reserveLeg(std::size_t index, const Document& document);
    bool maintainReservations(const Document& document);
    bool recoverReservations(const Document& document, std::size_t trigger, bool braking = false);
    bool failReservation(std::size_t index, const char* code, const char* explanation);
    std::shared_ptr<beyond_the_stars::NavigationCongestion> traffic_;
    double nextTrafficCollection_{};
    bool collectTraffic(const Document& document);
    void reconsiderTraffic(ActorState& state,
                           const ActorDefinition& definition,
                           const Document& document);
    struct AgentGround {
        std::shared_ptr<beyond_the_stars::GroundNavigationProvider> provider =
            std::make_shared<beyond_the_stars::GroundNavigationProvider>();
        beyond_the_stars::GroundDebugSnapshot debug;
        beyond_the_stars::NavigationInspection inspection;
    };
    std::vector<std::shared_ptr<AgentGround>> agentGround_;
    bool buildAgentGround(const Document& document,
                          const beyond_the_stars::GroundBuildSettings& worldSettings);
    bool stepFrame(const Document& document);
    bool prepareActorCommands(const Document& document);
    bool prepareActionCommand(std::size_t index,
                              const ActorDefinition& definition,
                              const beyond_the_stars::MovementState& observation,
                              beyond_the_stars::MovementCommand& command);
    bool acceptActorCommand(std::size_t index,
                            const ActorDefinition& definition,
                            const beyond_the_stars::MovementCommand& command);
    bool certifyActorFrame(const Document& document,
                           const beyond_the_stars::IPhysicalAvoidance& physicalAvoidance,
                           std::chrono::steady_clock::time_point started);
    bool commitActorFrame(const beyond_the_stars::IPhysicalAvoidance& physicalAvoidance);
    bool proposeDynamics(const Document& document);
    bool validateDrivenBodies(const Document& document);
    std::shared_ptr<beyond_the_stars::NavigationMotionModelRegistry> models_;
    void resetReport(const Document& document);
    void auditFrame(const Document& document, bool initial);
    void fail(std::size_t index,
              std::string code,
              std::string explanation,
              Vec3 position,
              float penetration = 0);
    RunReport report_;
    RunTimeline timeline_;
    std::shared_ptr<BodyAudit> bodyAudit_;
    beyond_the_stars::PathResult findRoute(ActorState& state,
                                           const ActorDefinition& definition,
                                           Vec3 destination,
                                           const beyond_the_stars::QueryOptions& options);
    bool planLeg(ActorState& state,
                 const ActorDefinition& definition,
                 const Document& document,
                 bool initial,
                 bool captureTraffic = true);
    bool
    advanceBehavior(ActorState& state, const ActorDefinition& definition, const Document& document);
    bool parkActor(ActorState& state, const ActorDefinition& definition);
    bool registerAvoidance(ActorState& state, const ActorDefinition& definition, bool moving);
    bool halted_{};
    std::uint64_t reportRevision_{std::numeric_limits<std::uint64_t>::max()};
    std::uint64_t revision_{std::numeric_limits<std::uint64_t>::max()};
    std::shared_ptr<beyond_the_stars::GroundNavigationProvider> ground_;
    std::shared_ptr<beyond_the_stars::Volume> volume_;
    beyond_the_stars::GroundDebugSnapshot debug_;
    beyond_the_stars::NavigationInspection groundInspection_, volumeInspection_;
    std::unique_ptr<beyond_the_stars::LocalAvoidanceSystem> avoidance_;
    std::vector<ActorState> actors_;
    FramePublication framePublication_;
    bool asynchronousIntents_{};
    std::shared_ptr<std::atomic_bool> intentCancellation_{std::make_shared<std::atomic_bool>()};
    // Retired first, before any source owner; future is joined before native work destruction.
    std::unique_ptr<RunnerIntentStep> intentStep_;
};
} // namespace bts_editor
