// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/action.h>
#include <rgn/navigation/navigation.h>

namespace rgn {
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
};

struct RobotActionPoll {
    DecisionStatus status;
    MissionActionPhase phase;
    MissionActionWait wait;
    // Only actions belonging to the host are returned here.
    std::optional<MissionActionOrder> order;
    NavigationProblem navigation;
};

struct RobotNavigationStatus {
    MissionActionTicket ticket;
    std::optional<NavigationSessionReport> planning;
    std::optional<ExecutionReport> execution;
    std::optional<SourceRevision> configuration;
    bool stopping, awaitingMissionReceipt;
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
    explicit Robot(std::shared_ptr<mission_detail::RobotStorage>) noexcept;
    std::shared_ptr<mission_detail::RobotStorage> data_;
};

struct RobotOpen {
    DecisionStatus status;
    std::optional<Robot> robot;
};

class RobotBuilder {
public:
    // A unique mission owner lifetime, distinct from other live instances.
    RobotBuilder(std::uint64_t owner, MovementBody) noexcept;
    RobotBuilder& mission(const StateMachine&) noexcept;
    RobotBuilder& usingProfile(const NavigationProfile&) noexcept;
    RobotBuilder& in(const NavigationContext&) noexcept;
    RobotBuilder& host(std::shared_ptr<RobotHost>) noexcept;
    // The input span lives through open(), which captures it under quota.
    RobotBuilder& navigationActions(std::span<const MissionActionId>, MissionResourceId) noexcept;
    [[nodiscard]] RobotOpen open(RobotLimits, WorkContext&, MissionTime start = {}) const noexcept;

private:
    std::uint64_t owner_;
    MovementBody body_;
    std::optional<StateMachine> mission_;
    std::optional<NavigationProfile> profile_;
    std::optional<NavigationContext> context_;
    std::shared_ptr<RobotHost> host_;
    std::span<const MissionActionId> navigationActions_;
    MissionResourceId movementResource_{};
};
}
