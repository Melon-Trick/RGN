// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/state_machine.h>

namespace rgn {
struct MissionEventPort {
    MissionEventId parent, child;
};

struct MissionOutputPort {
    MissionFactId child, parent;
};

struct MissionSubmachineLimits {
    std::size_t maximumBytes, maximumScratchBytes, maximumActiveTimers;
};

struct MissionSubmachine {
    MissionStateId owner;
    StateMachine definition;
    // A unit event reserved for these exits in the parent definition.
    MissionEventId completed;
    MissionSubmachineLimits limits;
    // The builder captures these spans and shares the immutable definition.
    // Inputs and outputs must declare identical types on both sides.
    std::span<const MissionEventPort> inputs;
    std::span<const MissionOutputPort> outputs;
};
}
