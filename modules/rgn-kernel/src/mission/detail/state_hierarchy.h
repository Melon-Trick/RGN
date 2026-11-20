// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/state_machine.h>
#include <limits>

namespace rgn::mission_detail {
inline constexpr auto noState = std::numeric_limits<std::size_t>::max();

struct HierarchyDeclaration {
    MissionStateId id;
    std::optional<MissionStateId> parent, initial;
    MissionHistory history;
};

struct HierarchyEntry {
    std::size_t parent{noState}, initialLeaf{noState}, depth{noState}, historySlot{noState};
    MissionHistory history{MissionHistory::none};
};

struct MachineStorage;
struct InstanceStorage;
struct TransitionEntry;

DecisionStatus compileHierarchy(MachineStorage&, std::size_t maximumNesting, WorkBudget&);

struct StateChange {
    std::size_t destination;
    std::size_t commonAncestor;
};

std::optional<StateChange>
prepareStateChange(const InstanceStorage&, const TransitionEntry&, WorkBudget&) noexcept;
void commitStateChange(InstanceStorage&, StateChange) noexcept;
}
