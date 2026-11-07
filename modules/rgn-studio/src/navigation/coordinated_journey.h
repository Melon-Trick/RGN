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
    std::vector<CoordinationEndpoints> additionalMembers{};
    std::vector<CoordinationSubgroup> subgroups{};
    std::uint64_t maximumAutomaticSubgroups{};
    bool reuseSlotInputs{true};
    // Indexed by body in the group. Missing entries use the scene profile's ports.
    std::vector<std::optional<std::array<MixedPort, 2>>> mixedPorts{};
};

struct CoordinationCheckWork {
    std::uint64_t preparation{}, snapshot{}, separation{};
    CoordinationProofWork separationParts{};
};

struct CoordinatedRecoveryReport {
    JourneyRecoveryPhase phase;
    ExecutionProblem trigger;
    std::optional<std::pmr::vector<MovementObservation>> stop;
};

struct CoordinatedJourneyReport {
    explicit CoordinatedJourneyReport(
        std::pmr::memory_resource* memory = std::pmr::get_default_resource())
        : routes(memory), completedPhases(memory), moving(memory), receipts(memory),
          observations(memory), routeBytes(memory) {}
    std::pmr::vector<SearchReport> routes;
    std::optional<NavigationSmoothing> smoothing; // Mixed itinerary, before calendar admission.
    SearchReport calendar{};
    std::size_t settledSlots{}, settledWindows{}, memberCount{};
    std::pmr::vector<std::uint64_t> completedPhases;
    std::pmr::vector<std::uint8_t> moving;
    std::pmr::vector<std::optional<ExecutionReceipt>> receipts;
    std::optional<CoordinatedRecoveryReport> recovery;
    JourneyPhase phase{};
    std::pmr::vector<MovementObservation> observations;
    ExecutionProblem execution{};
    std::uint64_t planningWork{}, physicalWork{};
    CoordinationCheckWork checkWork{};
    std::pmr::vector<std::size_t> routeBytes;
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
    // The desktop projects the leading pair without copying the group.
    std::array<MovementObservation, 2> observations() const noexcept;
    JourneyReport inspection() const noexcept;
    // Explicit owning diagnostic snapshot. Its copies use the diagnostic
    // allocator and remain valid after subsequent steps.
    CoordinatedJourneyReport report() const;
    const MovementSequence* prepared(std::size_t member) const noexcept;

private:
    struct Host;
    struct Attempt;
    std::unique_ptr<Host> host_;
    std::unique_ptr<Attempt> attempt_;
    ExecutionProblem startProblem_;
};
} // namespace rgn::studio
