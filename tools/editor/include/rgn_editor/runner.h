#pragma once
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/avoidance/physical_avoidance.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/volume/volume.h>

#include <chrono>
#include <future>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <rgn_editor/action_session.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/avoidance/runtime.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/coordination/cohorts/braking_cohort.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>
#include <rgn_editor/motion_preview.h>
#include <rgn_editor/navigation/build.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/retained_routing.h>
#include <rgn_editor/runner/frame_publication.h>
#include <rgn_editor/runner/intent_step.h>
#include <rgn_editor/runner_continuation.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/timeline/run_timeline.h>
#include <rgn_editor/timing.h>

namespace rgn_editor {
class Runner {
public:
    explicit Runner(std::shared_ptr<rgn::NavigationMotionModelRegistry> models =
                        std::make_shared<rgn::NavigationMotionModelRegistry>())
        : models_(std::move(models)) {}
    [[nodiscard]] const auto& motionModels() const {
        return models_;
    }
    static constexpr float timeStep = simulationStepSeconds;
    /// No continuation requests an explicit fresh reset. A continuation prepares a
    /// private candidate in an empty Runner; replacing a live Runner first requires
    /// its complete captured source to remain current. Refusal preserves execution.
    bool rebuild(const Document& document,
                 const RunnerContinuation* continuation = nullptr,
                 const RunnerRoutingCache* routing = nullptr);
    [[nodiscard]] RunnerRoutingCache routingCache() const;
    bool reset(const Document& document);
    /// Continuous actors with complete observations; the worker validates geometry before
    /// publication.
    [[nodiscard]] std::optional<RunnerContinuation> continuation() const;
    /// Revalidate a captured source before replacing this live Runner. No allocation,
    /// cancellation, publication or retry; pending workers/engaged actions refuse it.
    [[nodiscard]] bool continuationCurrent(const RunnerContinuation&) const;
    bool step(const Document& document);
    [[nodiscard]] ActorPublicationWorkspaceInfo publicationStorage() const noexcept;
    [[nodiscard]] ActorContinuationAudit reservedExecutionAudit() const noexcept;
    /// Invoke the persisted permission once; scene loading/reset never invoke it.
    /// One new ledger/deadline spans preparation and the captured execution owner.
    [[nodiscard]] StationaryActorCohortInfo prepareConfiguredStationaryCohort(const Document&);
    /// Explicit synchronous replacement from a complete rest snapshot. The grant
    /// start/step must match this runner. Never brakes, retries, changes a goal or
    /// clears recorded failures. Callback exceptions publish nothing and propagate.
    /// A successful operation installs the table and sole native execution owner.
    /// An old recovery in its braking phase can transfer only at exact physical
    /// rest; it is retired after publication. Refusal preserves its ownership.
    [[nodiscard]] StationaryActorCohortInfo
    prepareStationaryCohort(const Document&,
                            const rgn::StationaryCohortGrant&,
                            std::span<const rgn::MovementPredictionMode>,
                            const rgn::QueryControl&);
    /// Explicit transfer from a completed captured braking authority. Inherits
    /// its ledger, absolute deadline and cancellation; no new QueryControl is
    /// accepted. The grant's step/order/certificate ceilings include all prior
    /// preparation work and refused handoff attempts on that authority. Runtime
    /// frames are not forecast credits. Foreign preparation exceptions exhaust admitted
    /// remaining credits. Refusal preserves old execution/occupations; success
    /// replaces both authorities atomically. No automatic retry/configured grant.
    [[nodiscard]] StationaryActorCohortInfo
    prepareRestedStationaryCohort(const Document&,
                                  const rgn::StationaryCohortGrant&,
                                  std::span<const rgn::MovementPredictionMode>);
    /// One explicit initial braking transaction for a complete unreserved group.
    /// Scene recovery capacities/margin and the caller's mandatory ledger/control
    /// govern the operation. Never invoked by build/load/reset or an automatic retry.
    /// Refusal preserves ordinary execution; success installs one reserved owner,
    /// retaining real momentum until native braking reaches rest, without arrival.
    [[nodiscard]] BrakingActorCohortInfo prepareInitialBrakingCohort(const Document&,
                                                                     const rgn::QueryControl&);
    /// Revokes authorization only; neither brakes nor moves a physical actor.
    void revokeReservedExecution() noexcept;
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
    /// Optional owner-thread completion wait with a caller-selected deadline. Publishes
    /// nothing: the pending frame still needs step(document), including stale/control checks.
    /// Returns false when no intent step exists or its wait expires; GUI polling is unchanged.
    [[nodiscard]] bool
    waitForIntentStepUntil(std::chrono::steady_clock::time_point deadline) const {
        return intentStep_ && intentStep_->waitUntilReady(deadline);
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
        return reportSource_ && reportSource_ == document.sourceIdentity()
               && reportRevision_ == document.revision;
    }
    void finishReport() {
        report_.stopped = true;
    }
    [[nodiscard]] const std::vector<ActorState>& actors() const {
        return actors_;
    }
    [[nodiscard]] const rgn::GroundDebugSnapshot& groundDebug(int actor = 0) const;
    [[nodiscard]] const std::shared_ptr<rgn::Volume>& volume() const {
        return navigation_.volume;
    }
    [[nodiscard]] const rgn::NavigationInspection& inspection(int actor = 0) const;
    [[nodiscard]] std::vector<const rgn::NavigationInspection*> inspections() const;
    [[nodiscard]] rgn::QueryCapabilities queryCapabilities(std::size_t actor) const;
    rgn::NavigationReservationRouteCatalogResult reservationCatalog;
    ArrivalPlacementAudit arrivalPlacement;
    RestedRetargetAudit restedRetarget;
    RestedRetargetAudit stationaryGuidance;
    StationaryActorCohortInfo stationaryCohort;
    BrakingActorCohortInfo initialBraking;
    double buildMs{}, stepMs{}, seconds{};
    double formationMs{};
    rgn::NavigationMovingFormationResult movingFormationResult;
    rgn::NavigationFormationResult formationResult;
    std::vector<rgn::NavigationFormationSlot> formationTargets;
    std::vector<double> formationCosts;
    std::vector<std::uint64_t> formationAgents;
    std::uint64_t formationFailedAgent{}, formationFailedSlot{};
    std::size_t formationForecastSteps{};
    std::size_t formationRoutingColdQueries{}, formationRoutingWarmQueries{};
    BuildMetrics buildMetrics;
    [[nodiscard]] const std::shared_ptr<rgn::RetainedMemoryBudget>& routingBudget() const {
        return routingBudget_;
    }
    [[nodiscard]] std::vector<rgn::NavigationCongestionObservation> trafficObservations() const {
        return traffic_ ? traffic_->observations()
                        : std::vector<rgn::NavigationCongestionObservation>{};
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
    StationaryActorCohortInfo
    prepareStationaryCohortImpl(const Document&,
                                const rgn::StationaryCohortGrant&,
                                std::span<const rgn::MovementPredictionMode>,
                                const rgn::QueryControl&,
                                const std::shared_ptr<IReservedActorContinuation>& parent = {});

    bool observeAvoidanceActors(const Document&);
    bool collectAvoidanceIntents(const Document&);
    std::size_t movingFormationPoint_{};
    std::optional<rgn::RetainedMemoryBudget::Reservation> movingFormationStorage_;
    std::vector<rgn::NavigationMovingFormationAgent> movingFormationMembers_;
    bool prepareMovingFormation(const Document& document);
    bool stepMovingFormation(const Document& document);
    bool stepAvoidance(const Document& document);
    bool acceptIntentStep(const rgn::AvoidanceIntentResult&);
    bool finishActorFrame(const Document&, std::chrono::steady_clock::time_point);
    bool applyActorFrame(const Document&, std::chrono::steady_clock::time_point);
    void
    recordActorFrame(const Document&, std::chrono::steady_clock::time_point, double nextSeconds);
    bool prepareReservedExecution(const Document&);
    bool admitReservedExecution(const Document&);
    bool stepReservedExecution(const Document&, std::chrono::steady_clock::time_point);
    std::shared_ptr<IReservedActorContinuation> reservedActorContinuation_;
    ActorContinuationAudit reservedExecutionFailure_;
    bool cohortPreparing_{};
    std::vector<rgn::AvoidanceMotionIntent> avoidanceIntents_;
    std::unique_ptr<rgn::NavigationFormation> formationMatching_;
    std::size_t formationEvaluationOffset_{};
    bool nextFormation(const Document& document);
    bool applyFormation(const Document& document);
    struct TrafficWork;
    std::future<std::shared_ptr<TrafficWork>> trafficWork_;
    bool asynchronousTraffic_{};
    double nextGroupTrafficCheck_{},
        lastGroupTrafficSwitch_{-std::numeric_limits<double>::infinity()};
    bool prepareFormation(const Document& document);
    /// Stage all native geometric proposals, requery and certify projected subsets, then publish
    /// together before registering avoidance. Disabled mode preserves the original routes.
    bool prepareArrivalPlacement(const Document& document);
    bool prepareArrivalActor(const Document& document,
                             std::size_t index,
                             rgn::NavigationArrivalSubset subset,
                             ActorState& candidate);
    bool prepareFormationCosts(const Document& document,
                               std::span<const std::size_t> indices,
                               std::span<const rgn::NavigationFormationAgent> agents,
                               std::span<const rgn::NavigationFormationSlot> slots);
    std::string actorConfiguration_;
    bool continuationSupported_{};
    [[nodiscard]] bool continuationReady() const;
    RunnerRoutingCache routingSeeds_;
    std::shared_ptr<rgn::RetainedMemoryBudget> routingBudget_;
    void resetBuildState(const Document& document);
    bool rebuildPrepared(const Document& document, const RunnerContinuation* continuation);
    bool reset(const Document& document, const RunnerContinuation* continuation);
    void initializeActors(const Document& document, const RunnerContinuation* continuation);
    void planActors(const Document& document, const RunnerContinuation* continuation);
    bool initializeTraffic(const Document& document);
    bool admitGroup(const Document& document, bool continued);
    std::shared_ptr<rgn::NavigationReservations> reservations_;
    bool reservationRecoveryRequested_{};
    bool reservationBrakeRequested_{};
    bool reservationResumePending_{};
    struct ReservationCatalogPreparation;
    bool prepareReservationCatalog(const Document& document);
    bool prepareReservations(const Document& document, bool continuation = false);
    bool reserveLeg(std::size_t index, const Document& document);
    bool maintainReservations(const Document& document);
    // Reconciliation may brake on conflict according to the public policy. Resume must
    // restore a moving schedule or refuse; an explicit brake remains a deliberate hold.
    enum class ReservationRecoveryRequest {
        reconcile,
        brake,
        resume
    };
    bool
    recoverReservations(const Document& document,
                        std::size_t trigger,
                        ReservationRecoveryRequest request = ReservationRecoveryRequest::reconcile);
    bool failReservation(std::size_t index, RunFailureKind code, const char* explanation);
    std::shared_ptr<rgn::NavigationCongestion> traffic_;
    double nextTrafficCollection_{};
    bool collectTraffic(const Document& document);
    void reconsiderTraffic(ActorState& state,
                           const ActorDefinition& definition,
                           const Document& document);
    bool stepFrame(const Document& document);
    enum class FrameReadiness {
        pending,
        ready,
        refused
    };
    FrameReadiness prepareOrdinaryFrame(const Document&);
    void updateArrivalRecovery(const Document&);
    bool finishPendingFrame(const Document&, std::chrono::steady_clock::time_point);

    bool prepareActorCommands(const Document& document);
    bool prepareActionCommand(std::size_t index,
                              const ActorDefinition& definition,
                              const rgn::MovementState& observation,
                              rgn::MovementCommand& command);
    bool acceptActorCommand(std::size_t index,
                            const ActorDefinition& definition,
                            const rgn::MovementCommand& command);
    bool certifyActorFrame(const Document& document,
                           const rgn::IPhysicalAvoidance& physicalAvoidance,
                           std::chrono::steady_clock::time_point started);
    struct ActorMotionWork;
    std::shared_ptr<ActorMotionWork> actorMotionWork_;
    bool commitActorFrame(const Document&, const rgn::IPhysicalAvoidance& physicalAvoidance);
    bool proposeDynamics(const Document& document);
    bool validateDrivenBodies(const Document& document, const rgn::IPhysicalAvoidance& physical);
    std::shared_ptr<rgn::NavigationMotionModelRegistry> models_;
    void resetReport(const Document& document);
    void auditFrame(const Document& document, bool initial);
    void fail(std::size_t index,
              RunFailureCode code,
              std::string explanation,
              Vec3 position,
              float penetration = 0);
    RunReport report_;
    RunTimeline timeline_;
    std::shared_ptr<BodyAudit> bodyAudit_;
    rgn::PathResult findRoute(ActorState& state,
                              const ActorDefinition& definition,
                              Vec3 destination,
                              const rgn::QueryOptions& options);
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
    std::shared_ptr<const DocumentSourceIdentity> documentSource_, reportSource_;
    std::uint64_t revision_{std::numeric_limits<std::uint64_t>::max()};
    NavigationBuildState navigation_;
    std::unique_ptr<IAvoidanceRuntime> avoidanceRuntime_;
    std::vector<ActorState> actors_;
    std::shared_ptr<IRestedArrivalRetarget> restedRetarget_;
    std::shared_ptr<IRestedArrivalRetarget> stationaryGuidance_;
    FramePublication framePublication_;
    bool asynchronousIntents_{};
    std::shared_ptr<std::atomic_bool> intentCancellation_{std::make_shared<std::atomic_bool>()};
    // Retired first, before any source owner; future is joined before native work destruction.
    std::unique_ptr<RunnerIntentStep> intentStep_;
};
} // namespace rgn_editor
