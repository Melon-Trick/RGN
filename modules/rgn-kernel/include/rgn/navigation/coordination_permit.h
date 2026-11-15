// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/avoidance.h>
#include <rgn/navigation/execution.h>

namespace rgn {
enum class CoordinationPermitState {
    idle,
    offered,
    committed,
    retiring
};

// One owner-thread registration in the host's permit policy. The host checks
// peer proofs and calls commit in the same transaction as the first effect,
// after all other fallible checks. It owns the geometry, actuation and receipts.
// Identity must be unique to this registration's lifetime, including reuses
// after it becomes idle. Peer proofs are neither copied nor retained here.
class CoordinationPermitRegistration {
public:
    explicit CoordinationPermitRegistration(std::uint64_t identity) noexcept
        : identity_(identity) {}
    CoordinationPermitRegistration(const CoordinationPermitRegistration&) = delete;
    CoordinationPermitRegistration& operator=(const CoordinationPermitRegistration&) = delete;

    MovementStatus offer(const MovementPhasePermit&, const MovementObservation&) noexcept;
    MovementStatus revoke(SourceRevision) noexcept;
    MovementStatus commit(const MovementCommand&, const MovementObservation&, WorkBudget&) noexcept;
    CoordinationPermitState state() const noexcept {
        return state_;
    }
    std::optional<double> protectedUntil() const noexcept;
    bool matches(const MovementCommand&, const MovementObservation&) const noexcept;
    // Called with the actual final advance at its physically checked endpoint,
    // with a newer observation still naming its owner. A begin, intermediate
    // advance, revoked offer or receipt alone cannot release protection.
    bool complete(const MovementCommand&,
                  const MovementObservation&,
                  double positionTolerance,
                  double velocityTolerance) noexcept;
    // The host has already verified and confirmed the joint fallback,
    // including the dependent's peers. Only an applied stop under this
    // registration can replace the nominal endpoint.
    bool completeInterruption(const MovementCommand&, const ExecutionReceipt&) noexcept;

private:
    std::uint64_t identity_, revision_{}, observationVersion_{}, firstSequence_{};
    SourceRevision source_{}, execution_{};
    MovementBody body_{};
    double sampledAt_{}, duration_{}, deadline_{};
    CoordinationPermitState state_{CoordinationPermitState::idle};
};
} // namespace rgn
