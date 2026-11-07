// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "journey.h"
#include <rgn/motion/coordination.h>
#include <rgn/planning/coordination_schedule.h>
#include <vector>

namespace rgn::studio {
struct CoordinationEndpoints {
    Vec3 spawn, goal;
};

struct CoordinatedJourneySettings {
    Vec3 secondSpawn, secondGoal; // Scene-local, like the first body's endpoints.
    std::uint64_t maximumSlots;
    std::size_t transactionBytes;
    NeighborLimits neighbors;
    AvoidancePopulationSettings population;
    CoordinationLimits separation;
    double trackingError;
    std::string supportMovement{}; // Explicit Studio catalogue selection for Ground.
    bool simultaneous{};
    bool rolling{}; // maximumSlots applies to each admitted window.
    std::optional<CoordinationEndpoints> third{};
    std::vector<CoordinationSubgroup> subgroups{};
    std::uint64_t maximumAutomaticSubgroups{};
    bool reuseSlotInputs{true};
};

struct CoordinationCheckWork {
    std::uint64_t preparation{}, snapshot{}, separation{};
    CoordinationProofWork separationParts{};
};

struct CoordinatedJourneyReport : CoordinationInspection {
    JourneyPhase phase;
    std::array<MovementObservation, studioCoordinationCapacity> observations;
    ExecutionProblem execution;
    std::uint64_t planningWork, physicalWork;
    CoordinationCheckWork checkWork{};
    std::array<std::size_t, studioCoordinationCapacity> routeBytes{};
    std::size_t peakWindowBytes{};
};

// Persistent bodies in a closed development scene. An explicit plan owns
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
    // Development host can withhold one applied receipt and deliver it later.
    bool deferNextReceipt(std::size_t member) noexcept;
    bool deliverDeferredReceipt() noexcept;
    void interrupt() noexcept;
    // Explicit development disturbance applied by the engaged physical host.
    bool disturb(std::size_t member, Vec3 impulse);
    bool released() const noexcept;
    EditIssue replaceScene(PreviewScene&&, JourneySettings);
    const JourneySettings& settings() const noexcept;
    const NavigationConfiguration& configuration() const noexcept;
    JourneyPhase phase() const noexcept;
    // The existing desktop view displays the leading pair. report() exposes
    // the full active prefix for development scenarios with another member.
    std::array<MovementObservation, 2> observations() const noexcept;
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
