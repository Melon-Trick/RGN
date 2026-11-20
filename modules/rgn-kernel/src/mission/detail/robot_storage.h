// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/robot.h>
#include <vector>

namespace rgn::mission_detail {
struct RobotRegistration {
    MissionActionId id;
    bool declared{};
};

struct RobotNavigationAttempt {
    RobotNavigationAttempt(MissionActionOrder order,
                           SourceRevision revision,
                           const RobotLimits& limits)
        : order(order), revision(revision), planning(limits.planningCredits),
          execution(limits.executionCredits) {}

    MissionActionOrder order;
    SourceRevision revision;
    WorkBudget planning, execution;
    // Destroy the session before its grants. Its authority borrows execution.
    std::unique_ptr<NavigationSession> session;
    bool stopping{}, issuedMovement{}, ownedMovement{};
};

struct DeferredRobotReceipt {
    MissionActionReceipt receipt;
    bool terminal;
};

struct RobotStorage {
    explicit RobotStorage(std::pmr::memory_resource& memory) : actions(&memory) {}
    QuotaResource* memory{};
    std::uint64_t executionSequence{};
    MovementBody body{};
    RobotLimits limits{};
    std::shared_ptr<RobotHost> host;
    std::optional<NavigationContext> context;
    std::optional<NavigationProfile> profile;
    std::optional<MissionInstance> mission;
    std::pmr::vector<RobotRegistration> actions;
    std::shared_ptr<RobotNavigationAttempt> attempt;
    std::optional<DeferredRobotReceipt> receipt;
    bool busy{};
};

bool navigationAction(const RobotStorage&, MissionActionId) noexcept;
void settleNavigation(RobotStorage&) noexcept;
DecisionStatus flushRobotReceipt(RobotStorage&, WorkBudget&) noexcept;
void beginNavigation(RobotStorage&, MissionActionOrder, RobotActionPoll&) noexcept;
void stopNavigation(RobotStorage&) noexcept;
void advanceNavigation(RobotStorage&, WorkContext&, RobotActionPoll&) noexcept;
}
