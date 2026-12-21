// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/action.h>
#include <rgn/navigation/navigation.h>
#include <chrono>
#include <span>

namespace rgn {
class RobotTraceWriter;
struct RobotRegionalRoute;
struct RobotRegionalDemand;
struct RobotRegionalHandoff;
struct RobotRegionalPermit;
struct RobotRegionalRestartKey;
struct RobotRegionalRestart;
namespace mission_detail {
struct RobotStorage;
}

struct RobotEndpoint {
    MovementState state;
    std::optional<NavigationSourceDomain> domain;
};

struct RobotStoppedStart {
    NavigationStop proof;
    std::optional<NavigationStopConnector> connector;
};

struct RobotNavigationRequest {
    std::shared_ptr<MovementWorld> world, snapshot;
    MovementObservation observation;
    RobotEndpoint initial, goal;
    NavigationSessionRevisions revisions;
    // The host namespaces this physical owner. A stopped departure uses a
    // different identity from its proof. Robot supplies the attempt revision.
    std::uint64_t executionIdentity;
    std::optional<RobotStoppedStart> stopped;
    // Regional requests use the live world for physical refinement. Revisions
    // identify the first window, published topology and private route query.
    std::shared_ptr<const RobotRegionalRoute> regional{};
};

struct RobotNavigationInput {
    DecisionStatus status;
    std::optional<RobotNavigationRequest> request;
};

struct RobotFollowingInput {
    DecisionStatus status;
    // The host owns these spans through the synchronous admission call.
    std::optional<NavigationFollowingInput> input;
};

// Navigation intent resolution and mission predicates use bounded borrowed
// context. The host settles the standard MovementCommand/ExecutionReceipt
// protocol separately and owns world and observation revisions.
class RobotHost : public MissionObservation {
public:
    virtual RobotNavigationInput
    resolveNavigation(const MissionActionOrder&, MovementBody, WorkContext&) = 0;
    // Owner-thread only. Publish demand into the host's shared frame. Neither
    // callback may apply movement or retain the borrowed work context.
    virtual void requestRegion(const RobotRegionalDemand&, WorkContext&) {}
    virtual bool permitRegional(const RobotRegionalHandoff&, RobotRegionalPermit&, WorkContext&) {
        return false;
    }
    // Supply the anchor and a fresh execution identity only when automatic
    // departure remains authorized. Refusal leaves the body stopped.
    virtual bool restartRegional(const RobotRegionalRestartKey&,
                                 const MovementObservation&,
                                 RobotRegionalRestart&,
                                 WorkContext&) {
        return false;
    }
    // With no following input, the session uses ordinary admission.
    virtual RobotFollowingInput
    resolveFollowing(const MissionActionOrder&, const MovementSequence&, WorkContext&) {
        return {DecisionStatus::ready, {}};
    }
};

struct RobotLimits {
    MissionInstanceLimits mission;
    std::size_t maximumBytes, maximumNavigationActions, maximumHostScratchBytes;
    std::uint64_t planningCredits, executionCredits, planningStepsPerPoll;
    // Positive when enabled. A callback already in progress cannot be preempted.
    std::optional<std::chrono::nanoseconds> maximumPlanningTimePerPoll{};
    [[nodiscard]] NavigationFrameLimits planningFrame() const noexcept {
        return {planningStepsPerPoll,
                maximumPlanningTimePerPoll.value_or(std::chrono::nanoseconds::max())};
    }
};

struct RobotActionPoll {
    DecisionStatus status;
    MissionActionPhase phase;
    MissionActionWait wait;
    // Only actions belonging to the host are returned here.
    std::optional<MissionActionOrder> order;
    NavigationProblem navigation;
};

struct RobotRegionalProgress {
    NavigationProblem problem;
    std::size_t confirmedTransfers, residentBytes;
    std::uint64_t planningWork, executionWork;
    std::size_t restarts{};
    bool restarting{};
};

struct RobotNavigationStatus {
    MissionActionTicket ticket;
    std::optional<NavigationSessionReport> planning;
    std::optional<ExecutionReport> execution;
    std::optional<SourceRevision> configuration;
    bool stopping, awaitingMissionReceipt;
    std::optional<RobotRegionalProgress> regional{};
    // Most recent metered planning poll, retained during execution.
    std::optional<NavigationFrameReport> frame{};
};

struct RobotMovementProposal {
    DecisionStatus status;
    std::optional<ExecutionProposal> proposal;
};

struct RobotMovementUpdate {
    DecisionStatus status;
    std::optional<ExecutionUpdate> update;
};

// One owner thread. Keep this owner alive until the outstanding physical
// commands and any claimed authority have been settled by the host.
class Robot {
public:
    Robot(Robot&&) noexcept = default;
    Robot& operator=(Robot&&) = delete;
    [[nodiscard]] MissionStateId state() const noexcept;
    [[nodiscard]] MissionPostStatus post(MissionEvent, WorkBudget&) noexcept;
    [[nodiscard]] MissionFactReading fact(MissionFactId, WorkBudget&) const noexcept;
    [[nodiscard]] DecisionStatus setFact(MissionFactWrite, WorkBudget&) noexcept;
    [[nodiscard]] MissionStep advance(MissionTime, WorkContext&) noexcept;
    [[nodiscard]] RobotActionPoll nextAction(WorkContext&) noexcept;
    [[nodiscard]] DecisionStatus receiveAction(const MissionActionReceipt&, WorkBudget&) noexcept;
    [[nodiscard]] DecisionStatus cancelAction(WorkBudget&) noexcept;
    [[nodiscard]] DecisionStatus resumeAction(WorkBudget&) noexcept;
    [[nodiscard]] bool hasOutstandingAction() const noexcept;
    [[nodiscard]] std::optional<RobotNavigationStatus> navigation() const noexcept;
    [[nodiscard]] std::optional<MovementObservation> arrival() const noexcept;
    [[nodiscard]] std::optional<NavigationStop> stopped() const noexcept;
    // Read-only inspection. Reconcile the existing command with the host.
    [[nodiscard]] const MovementCommand* pendingMovement() const noexcept;
    [[nodiscard]] RobotMovementProposal
    proposeMovement(const MovementObservation&,
                    double step,
                    WorkBudget&,
                    const AvoidancePhaseInput* = nullptr) noexcept;
    [[nodiscard]] RobotMovementUpdate receiveMovement(const ExecutionReceipt&,
                                                      WorkBudget&) noexcept;

private:
    friend class RobotBuilder;
    friend class RobotJourney;
    [[nodiscard]] const MissionActionReceipt* terminalReceipt() const noexcept;
    explicit Robot(std::shared_ptr<mission_detail::RobotStorage>) noexcept;
    std::shared_ptr<mission_detail::RobotStorage> data_;
};

struct RobotOpen {
    DecisionStatus status;
    std::optional<Robot> robot;
};

// A single destination uses one invocation and one body claim. The caller
// controls bytes separately for its immutable plan, machine and live action.
struct RobotJourneyLimits {
    RobotLimits robot;
    std::size_t planBytes, machineBytes, actionBytes;
};

enum class RobotJourneyPhase {
    planning,
    moving,
    reconciling,
    stopping,
    settling,
    arrived,
    cancelled,
    failed
};

struct RobotJourneyStep {
    DecisionStatus status;
    RobotJourneyPhase phase;
    // Present once only. Before applying it, the target must atomically
    // recheck authorization. A lost receipt requires reconciliation.
    std::optional<MovementCommand> command;
    ExecutionEvent event{ExecutionEvent::none};
};

// One standard mission, driven by the host thread. Retain the journey through
// cancellation until finished(). Destruction cannot physically stop a body.
class RobotJourney {
public:
    RobotJourney(RobotJourney&&) noexcept = default;
    RobotJourney& operator=(RobotJourney&&) = delete;
    [[nodiscard]] RobotJourneyStep tick(MissionTime now,
                                        const MovementObservation&,
                                        double step,
                                        WorkContext&,
                                        const AvoidancePhaseInput* = nullptr) noexcept;
    // Synchronous target adapter. Makes at most one submit OR reconcile call.
    // Reports its event without handing the caller a second command to apply.
    [[nodiscard]] RobotJourneyStep tick(MissionTime now,
                                        const MovementObservation&,
                                        double step,
                                        WorkContext&,
                                        MovementCommandTarget&,
                                        WorkContext& physical,
                                        const AvoidancePhaseInput* = nullptr) noexcept;
    // Observe the same dispatch without taking ownership of the writer.
    // The writer and host event bytes must remain valid through this call.
    [[nodiscard]] RobotJourneyStep tick(MissionTime now,
                                        const MovementObservation&,
                                        double step,
                                        WorkContext&,
                                        MovementCommandTarget&,
                                        WorkContext& physical,
                                        RobotTraceWriter&,
                                        std::span<const std::byte> events = {},
                                        const AvoidancePhaseInput* = nullptr) noexcept;
    [[nodiscard]] RobotMovementUpdate receiveMovement(const ExecutionReceipt&,
                                                      WorkBudget&) noexcept;
    // Latches even when the next tick has no work. There is no implicit resume.
    void cancel() noexcept;
    [[nodiscard]] bool finished() const noexcept;
    [[nodiscard]] RobotJourneyPhase phase() const noexcept;
    [[nodiscard]] const MovementCommand* pendingMovement() const noexcept;
    [[nodiscard]] std::optional<RobotNavigationStatus> navigation() const noexcept;
    [[nodiscard]] std::optional<MovementObservation> arrival() const noexcept;
    [[nodiscard]] std::optional<NavigationStop> stopped() const noexcept;
    [[nodiscard]] NavigationProblem problem() const noexcept {
        return problem_;
    }
    [[nodiscard]] DecisionStatus failure() const noexcept {
        return failure_;
    }

private:
    friend class RobotBuilder;
    RobotJourney(Robot&&, MissionTime) noexcept;
    [[nodiscard]] RobotJourneyStep tickTarget(MissionTime now,
                                              const MovementObservation&,
                                              double step,
                                              WorkContext&,
                                              MovementCommandTarget&,
                                              WorkContext& physical,
                                              RobotTraceWriter*,
                                              std::span<const std::byte> events,
                                              const AvoidancePhaseInput*) noexcept;
    RobotJourneyStep settle(MissionTime, WorkContext&) noexcept;
    Robot robot_;
    MissionTime time_;
    RobotJourneyPhase phase_{RobotJourneyPhase::planning};
    DecisionStatus failure_{DecisionStatus::ready};
    NavigationProblem problem_{};
    std::optional<RobotNavigationStatus> last_;
    std::optional<MovementObservation> arrival_;
    std::optional<NavigationStop> stopped_;
    bool cancelling_{}, stopSent_{}, busy_{};
};

struct RobotJourneyOpen {
    DecisionStatus status;
    std::optional<RobotJourney> journey;
};

class RobotBuilder {
public:
    // A unique mission owner lifetime, distinct from other live instances.
    RobotBuilder(std::uint64_t owner, MovementBody) noexcept;
    RobotBuilder& mission(const StateMachine&) noexcept;
    RobotBuilder& usingProfile(const NavigationProfile&) noexcept;
    RobotBuilder& in(const NavigationContext&) noexcept;
    // Alternative to a fixed local context. Use the profile's static strategy
    // for both route selection and physical refinement.
    RobotBuilder& regional(std::shared_ptr<const SearchRegistry>) noexcept;
    RobotBuilder& host(std::shared_ptr<RobotHost>) noexcept;
    // The input span lives through open(), which captures it under quota.
    RobotBuilder& navigationActions(std::span<const MissionActionId>, MissionResourceId) noexcept;
    [[nodiscard]] RobotOpen open(RobotLimits, WorkContext&, MissionTime start = {}) const noexcept;
    // Alternative to mission() and navigationActions(). The destination is
    // the typed order input resolved by RobotHost::resolveNavigation.
    [[nodiscard]] RobotJourneyOpen navigateTo(MissionValue destination,
                                              RobotJourneyLimits,
                                              WorkContext&,
                                              MissionTime start = {}) const noexcept;

private:
    std::uint64_t owner_;
    MovementBody body_;
    std::optional<StateMachine> mission_;
    std::optional<NavigationProfile> profile_;
    std::optional<NavigationContext> context_;
    std::shared_ptr<const SearchRegistry> regional_;
    std::shared_ptr<RobotHost> host_;
    std::span<const MissionActionId> navigationActions_;
    MissionResourceId movementResource_{};
};
}
