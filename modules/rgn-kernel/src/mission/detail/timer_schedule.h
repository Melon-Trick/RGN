// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "state_hierarchy.h"

namespace rgn::mission_detail {
struct TimerEntry {
    MissionStateId owner;
    MissionEventId event;
    MissionTime delay;
    std::size_t ordinal;
    std::size_t ownerSlot{};
};

struct ActiveTimer {
    MissionTime deadline;
    std::size_t definition;
};

DecisionStatus prepareTimers(const InstanceStorage&,
                             std::optional<StateChange>,
                             std::size_t fired,
                             MissionTime,
                             WorkBudget&) noexcept;
void commitTimers(InstanceStorage&,
                  std::optional<StateChange>,
                  std::size_t fired,
                  MissionTime) noexcept;
}
