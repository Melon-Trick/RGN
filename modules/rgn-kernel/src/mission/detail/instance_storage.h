// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "machine_storage.h"
#include "ordered_selection.h"
#include "submachine_run.h"

namespace rgn::mission_detail {
struct InstanceStorage {
    explicit InstanceStorage(std::pmr::memory_resource& memory)
        : queue(&memory), facts(&memory), history(&memory), timers(&memory) {}
    std::shared_ptr<const MachineStorage> machine;
    std::shared_ptr<SubmachineRun> submachines;
    std::shared_ptr<AttachedAction> action;
    std::optional<std::uint64_t> actionOwner;
    std::uint64_t actionGeneration{};
    std::pmr::vector<MissionEvent> queue;
    std::pmr::vector<std::optional<MissionValue>> facts;
    std::pmr::vector<std::size_t> history;
    std::pmr::vector<ActiveTimer> timers;
    std::size_t nextTimer{noState};
    std::size_t maximumActiveTimers{};
    std::optional<MissionEventId> completion;
    std::size_t active{}, head{}, tail{}, count{};
    MissionTime time{};
    std::size_t maximumScratchBytes{};
    bool advancing{};
    // Also owned by the shared allocator of this storage.
    QuotaResource* memory{};
};

struct TransitionSelection {
    OrderedSelection selection;
    std::size_t peakScratchBytes;
};

TransitionSelection selectTransition(const InstanceStorage&,
                                     const MissionObservationView&,
                                     MissionObservation&,
                                     WorkContext&) noexcept;
}
