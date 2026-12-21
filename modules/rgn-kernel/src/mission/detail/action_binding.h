// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "state_hierarchy.h"
#include <rgn/mission/action.h>
#include <vector>

namespace rgn::mission_detail {
// Settlement and event publication must agree. Stopping still holds
// authority until its final receipt is confirmed.
constexpr bool terminalAction(MissionActionPhase phase) noexcept {
    return phase == MissionActionPhase::succeeded || phase == MissionActionPhase::failed
           || phase == MissionActionPhase::cancelled;
}

struct BoundActionOutput {
    MissionActionOutput declaration;
    std::size_t slot{};
};

struct BoundAction {
    BoundAction(const MissionActionBinding&,
                std::shared_ptr<const ActionPlanStorage>,
                std::pmr::memory_resource&);

    MissionActionRunLimits limits;
    MissionEventId succeeded, failed, cancelled;
    std::shared_ptr<const ActionPlanStorage> plan;
    std::pmr::vector<BoundActionOutput> outputs;

    MissionActionOpen open(MissionActionScope, WorkContext&) const noexcept;
};

DecisionStatus compileActionBindings(MachineStorage&, WorkBudget&) noexcept;

struct AttachedAction {
    MissionActionRun run;
    const BoundAction* binding;
    std::size_t scope;
    std::optional<MissionEventId> outcome;
};

struct ActionChange {
    DecisionStatus status;
    bool retire{};
    std::shared_ptr<AttachedAction> launch;
};

ActionChange prepareActionChange(InstanceStorage&,
                                 const InstanceStorage&,
                                 const TransitionEntry*,
                                 bool changed,
                                 bool consumesOutcome,
                                 std::size_t scope,
                                 WorkContext&) noexcept;
void publishActionChange(InstanceStorage&, ActionChange) noexcept;
}
