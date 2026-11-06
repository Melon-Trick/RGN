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
    std::optional<std::size_t> movingMember;
    std::array<std::optional<ExecutionReceipt>, 2> receipts;
};

// Two persistent bodies in a closed development scene. An explicit plan owns
// its own grants and borrows the published geometry. The scene outlives the
// journey; replaceScene is its owner-thread publication boundary.
class CoordinatedJourney {
public:
    CoordinatedJourney(PreviewScene&,
                       JourneySettings,
                       CoordinatedJourneySettings,
                       std::pmr::memory_resource&);
    ~CoordinatedJourney();
    bool plan(bool reverse = false); // Start from the observed poses and shared clock.
    void step();
    void interrupt() noexcept;
    bool released() const noexcept;
    EditIssue replaceScene(PreviewScene&&, JourneySettings);
    const JourneySettings& settings() const noexcept;
    const NavigationConfiguration& configuration() const noexcept;
    CoordinatedJourneyReport report() const noexcept;
    const MovementSequence* prepared(std::size_t member) const noexcept;

private:
    struct Host;
    struct Attempt;
    std::unique_ptr<Host> host_;
    std::unique_ptr<Attempt> attempt_;
    ExecutionProblem startProblem_;
};
} // namespace rgn::studio
