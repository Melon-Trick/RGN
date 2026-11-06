// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "journey.h"
#include <rgn/motion/coordination.h>

namespace rgn::studio {
struct CoordinatedJourneySettings {
    Vec3 secondSpawn, secondGoal; // Scene-local, like the first body's endpoints.
    std::uint64_t maximumSlots;
    std::size_t transactionBytes;
    NeighborLimits neighbors;
    AvoidancePopulationSettings population;
    CoordinationLimits separation;
    double trackingError;
};

struct CoordinatedJourneyReport {
    JourneyPhase phase;
    std::array<MovementObservation, 2> observations;
    std::array<SearchReport, 2> routes;
    SearchReport calendar;
    ExecutionProblem execution;
    std::size_t settledSlots;
    std::uint64_t planningWork, physicalWork;
};

// One explicit attempt in a closed development scene. The owner keeps the
// scene and its immutable geometry alive. A revision fences further effects.
// The model neither drives a window nor owns a scheduler thread.
class CoordinatedJourney {
public:
    CoordinatedJourney(const PreviewScene&,
                       JourneySettings,
                       CoordinatedJourneySettings,
                       std::pmr::memory_resource&);
    ~CoordinatedJourney();
    void plan(); // Start planning. Each step advances at most one search slice.
    void step();
    void interrupt() noexcept;
    CoordinatedJourneyReport report() const noexcept;
    const MovementSequence* prepared(std::size_t member) const noexcept;

private:
    struct Attempt;
    std::unique_ptr<Attempt> attempt_;
};
} // namespace rgn::studio
