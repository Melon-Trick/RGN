// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>

namespace rgn::navigation_detail {
struct PreparedGuideRecovery {
    MovementPreparation movement;
    std::size_t targetPhase;
    std::size_t peakBytes;
};

PreparedGuideRecovery prepareGuideRecovery(const MovementSequence&,
                                           std::size_t first,
                                           const MovementObservation&,
                                           const MovementPhasePolicy&,
                                           GuideRecoveryLimits,
                                           MovementWorld&,
                                           MovementChecks,
                                           WorkBudget&,
                                           std::pmr::memory_resource&);
} // namespace rgn::navigation_detail
