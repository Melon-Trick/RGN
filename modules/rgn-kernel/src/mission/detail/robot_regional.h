// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/robot.h>
#include <rgn/mission/robot_regional.h>
#include <rgn/planning/regional_route_search.h>

namespace rgn::mission_detail {
struct RobotStorage;

// The attempt owns both grants. The route and its borrowed path outlive the
// refinement. Destroy the authority first so lease retirement can use the host.
struct RobotRegionalAttempt {
    RobotRegionalAttempt(RobotStorage&, const RobotNavigationRequest&);
    DecisionStatus prepare(RobotStorage&, const MovementObservation&);
    RobotMovementProposal
    propose(RobotStorage&, const MovementObservation&, double, const AvoidancePhaseInput*);
    ExecutionUpdate acknowledge(const ExecutionReceipt&);
    RobotRegionalProgress progress(const RobotStorage&) const noexcept;
    bool confirmedArrival{};

    RobotRegionalRoute route;
    std::shared_ptr<MovementWorld> world;
    NavigationSessionRevisions revisions;
    MovementObservation initial;
    MovementState goal;
    RegionalRouteRepair repair;
    RegionalRouteSearch search;
    NavigationBuilder builder;
    std::optional<RegionalRouteRefinement> refinement;
    NavigationProblem problem{};
    std::optional<MovementExecution> authority;

private:
    struct Window {
        SourceRevision revision;
        MovementState terminal;
        std::size_t phases;
    };
    Window current{}, successor{};
    std::size_t index{}, retries{};
    bool staged{};

    DecisionStatus select(RobotStorage&);
    DecisionStatus missing(RobotStorage&, SourceRevision, const MovementObservation&);
    DecisionStatus admit(RobotStorage&, SourceRevision);
    DecisionStatus fail(NavigationProblem) noexcept;
    bool last(std::size_t) const noexcept;
    void confirm(ExecutionEvent) noexcept;
};
} // namespace rgn::mission_detail
