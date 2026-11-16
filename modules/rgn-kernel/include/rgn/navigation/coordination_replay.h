// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include <rgn/planning/coordination_schedule.h>

namespace rgn {
struct CoordinationReplayRoute {
    MovementBody body;
    std::span<const MovementState> states;      // Initial state followed by one endpoint per leg.
    std::span<const SourceRevision> legModels;  // One revision per leg.
    std::span<const SourceRevision> holdModels; // One revision per state.
};
struct CoordinationReplayInput {
    const MovementExecution* execution;
    MovementObservation observation;
};
struct CoordinationReplayMember {
    // Caller-owned storage reserved for the cursor until it is destroyed.
    std::uint64_t authorityIdentity{};
    MovementObservation before{};
    MovementState terminal{};
    SourceRevision model{};
    bool checked{};
};
enum class CoordinationReplayStatus {
    ready,
    awaitingBoundary,
    awaitingReceipt,
    completed,
    stale,
    invalid,
    stateLimit,
    numericRange,
    workLimit,
    refused
};

// Owner-thread calendar cursor. Borrow the exact copied path and the same
// ordered immutable body routes used by its planning world. Each operation
// borrows live executions only during the call. After open, it verifies
// their instance identities in route order. The caller owns command
// publication, atomic permit checks and reconciliation.
// This cursor creates no authority, issues no commands and writes no receipts.
class CoordinationReplay {
public:
    CoordinationReplay(const CoordinationSchedule&,
                       const SearchReport&,
                       std::span<const SearchPathStep>,
                       std::span<const CoordinationReplayRoute>,
                       std::span<CoordinationReplayMember>) noexcept;
    CoordinationReplay(const CoordinationReplay&) = delete;
    CoordinationReplay& operator=(const CoordinationReplay&) = delete;

    std::size_t nextSlot() const noexcept {
        return next_;
    }
    [[nodiscard]] CoordinationReplayStatus open(std::span<const CoordinationReplayInput>,
                                                std::span<std::uint64_t> progress,
                                                WorkBudget&) noexcept;
    // Immediately before submit, validate this member's pending begin against
    // a fresh host observation. The host still atomically checks actual effects.
    [[nodiscard]] CoordinationReplayStatus approve(std::size_t member,
                                                   const MovementExecution&,
                                                   const MovementObservation& fresh,
                                                   WorkBudget&) noexcept;
    // Read arrivals accepted by the existing authorities. A stale calendar
    // still settles past effects; only later publications are refused.
    [[nodiscard]] CoordinationReplayStatus settle(std::span<const MovementExecution* const>,
                                                  WorkBudget&) noexcept;

private:
    const CoordinationSchedule& schedule_;
    SearchReport report_;
    std::span<const SearchPathStep> path_;
    std::span<const CoordinationReplayRoute> routes_;
    std::span<CoordinationReplayMember> storage_;
    std::size_t next_{};
    double duration_{}, end_{};
    bool open_{};
};
} // namespace rgn
