// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "submachine_storage.h"

namespace rgn::mission_detail {
struct SubmachineFrame {
    std::shared_ptr<InstanceStorage> instance;
    const MountedMachine* mount;
};

struct SubmachineRun {
    SubmachineRun(std::pmr::memory_resource& memory, std::size_t depth)
        : active(&memory), pending(&memory), maximumDepth(depth) {}

    std::pmr::vector<SubmachineFrame> active, pending;
    std::size_t maximumDepth;
    std::size_t activeTimers{};
    std::optional<MissionTime> nextDeadline;
    std::size_t deadlineScope{};
    std::optional<std::size_t> completionScope;
};

struct OpenedFrame {
    DecisionStatus status;
    std::shared_ptr<InstanceStorage> instance;
};

OpenedFrame openFrame(std::shared_ptr<const MachineStorage>,
                      MissionInstanceLimits,
                      WorkContext&,
                      MissionTime) noexcept;
DecisionStatus openSubmachines(InstanceStorage&, std::size_t maximumDepth, WorkContext&) noexcept;
DecisionStatus prepareSubmachines(InstanceStorage&,
                                  std::size_t scope,
                                  std::size_t destination,
                                  MissionTime,
                                  WorkContext&) noexcept;
void publishSubmachines(InstanceStorage&, std::size_t scope) noexcept;
void publishCompletion(InstanceStorage&) noexcept;
void refreshMissionInputs(InstanceStorage&) noexcept;

InstanceStorage& frameAt(InstanceStorage&, std::size_t depth) noexcept;
bool terminalLeaf(const MachineStorage&, std::size_t leaf) noexcept;
std::optional<MissionTime> nextDeadline(const InstanceStorage&) noexcept;

enum class MissionInputSource {
    external,
    deadline,
    completion,
    action
};

struct MissionInput {
    MissionEvent event;
    std::size_t sourceDepth;
    MissionInputSource source;
    std::size_t timerIndex{noState};
    std::optional<std::size_t> timerOrdinal;
};

std::optional<MissionInput> selectMissionInput(InstanceStorage&, MissionTime) noexcept;
std::size_t routeMissionInput(const InstanceStorage&, MissionInput&, WorkBudget&) noexcept;
void consumeMissionInput(InstanceStorage&,
                         const MissionInput&,
                         std::size_t worker,
                         MissionTime) noexcept;
}
