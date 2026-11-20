// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "instance_storage.h"

namespace rgn::mission_detail {
struct PreparedMissionStep {
    DecisionStatus status;
    const TransitionEntry* transition{};
    std::optional<StateChange> stateChange;
    std::size_t peakScratchBytes{};
};

// The caller owns input selection and the publication of its receipt.
// Preparation reads a stable frame and reserves all work for its mutation.
PreparedMissionStep prepareMissionStep(const InstanceStorage&,
                                       const MissionObservationView&,
                                       MissionObservation&,
                                       std::size_t firedTimer,
                                       WorkContext&) noexcept;
void publishMissionStep(InstanceStorage&,
                        const PreparedMissionStep&,
                        std::size_t firedTimer,
                        MissionTime) noexcept;
}
