// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "state_hierarchy.h"
#include <rgn/mission/submachine.h>
#include <vector>

namespace rgn::mission_detail {
struct ResolvedOutputPort {
    MissionOutputPort declaration;
    std::size_t childSlot{}, parentSlot{};
};

struct MountedMachine {
    MountedMachine(const MissionSubmachine&,
                   std::shared_ptr<const MachineStorage>,
                   std::pmr::memory_resource&);

    MissionStateId owner;
    MissionEventId completed;
    MissionSubmachineLimits limits;
    std::shared_ptr<const MachineStorage> definition;
    std::pmr::vector<MissionEventPort> inputs;
    std::pmr::vector<ResolvedOutputPort> outputs;
    std::size_t ownerSlot{};
};

DecisionStatus compileSubmachines(MachineStorage&, WorkBudget&) noexcept;

const MountedMachine* findMount(const MachineStorage&, std::size_t state, WorkBudget&) noexcept;
std::optional<MissionEventId> mapInput(const MountedMachine&, MissionEventId, WorkBudget&) noexcept;
}
