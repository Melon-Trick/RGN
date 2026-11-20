// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "machine_storage.h"
#include "ordered_selection.h"

namespace rgn::mission_detail {
struct InstanceStorage {
    explicit InstanceStorage(std::pmr::memory_resource& memory) : queue(&memory), facts(&memory) {}
    std::shared_ptr<const MachineStorage> machine;
    std::pmr::vector<MissionEvent> queue;
    std::pmr::vector<std::optional<MissionValue>> facts;
    std::size_t active{}, head{}, tail{}, count{};
    MissionTime time{};
    std::size_t maximumScratchBytes{};
    bool advancing{};
    // Also owned by the shared allocator of this storage.
    const QuotaResource* memory{};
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
