// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "force_host.h"
#include <rgn/navigation/coordination_permit.h>

namespace rgn::studio::simulation {
struct ForcePermitPeer {
    const ForceHost& host;
    const MovementExecution& execution;
    SourceRevision source;
    const ForceStop* stop{};
    const ForceStopWindow* window{};
};

class ForcePermitSlot {
public:
    explicit ForcePermitSlot(std::uint64_t identity)
        : identity_(identity), registration_(identity) {}
    CoordinationPermitState state() const noexcept {
        return registration_.state();
    }

private:
    friend class ForcePermitCoordination;
    const std::uint64_t identity_;
    CoordinationPermitRegistration registration_;
    std::optional<MovementPhasePermit> permit_;
    std::span<const ForcePermitPeer> peers_;
    const ForceHost* dependent_{};
    SourceRevision dependentSource_{};
};

// Serialized host policy. Slot identities are unique. The caller owns the
// slots, dependent/peer hosts, execution objects and immutable permit/branch
// arrays through physical release. No allocation or separate receipt history.
class ForcePermitCoordination final : public ForceCoordination {
public:
    ForcePermitCoordination(std::span<ForcePermitSlot> slots,
                            std::size_t maximumPeers,
                            double positionTolerance,
                            double velocityTolerance)
        : slots_(slots), maximumPeers_(maximumPeers), positionTolerance_(positionTolerance),
          velocityTolerance_(velocityTolerance) {}

    MovementStatus offer(const MovementPhasePermit& permit,
                         const ForceHost& dependent,
                         std::span<const ForcePermitPeer> peers,
                         WorkBudget& work) noexcept {
        auto* slot = find(permit.revision.identity, &work);
        if (work.exhausted())
            return MovementStatus::workLimit;
        if (!slot || peers.empty() || peers.size() != permit.peers.size()
            || !std::isfinite(positionTolerance_) || positionTolerance_ < 0
            || !std::isfinite(velocityTolerance_) || velocityTolerance_ < 0)
            return MovementStatus::invalidInput;
        if (peers.size() > maximumPeers_)
            return MovementStatus::phaseLimit;
        for (std::size_t i = 0; i < peers.size(); ++i) {
            if (!work.consume(1))
                return MovementStatus::workLimit;
            const auto& peer = peers[i];
            const auto& proof = permit.peers[i];
            const auto revision = peer.window ? std::optional(peer.window->revision())
                                  : peer.stop ? std::optional(peer.stop->description().revision)
                                              : std::nullopt;
            if (proof.body.value == permit.body.value || (peer.stop && peer.window)
                || peer.host.snapshot().body.value != proof.body.value
                || proof.contingency != revision)
                return MovementStatus::invalidInput;
        }
        const auto observed = dependent.snapshot();
        const auto status = slot->registration_.offer(permit, observed);
        if (status == MovementStatus::ready) {
            slot->permit_ = permit;
            slot->peers_ = peers;
            slot->dependent_ = &dependent;
            slot->dependentSource_ = observed.source;
        }
        return status;
    }

    MovementStatus revoke(SourceRevision revision) noexcept {
        auto* slot = find(revision.identity);
        if (!slot)
            return MovementStatus::stale;
        const auto status = slot->registration_.revoke(revision);
        if (status == MovementStatus::ready && slot->state() == CoordinationPermitState::idle)
            release(*slot);
        return status;
    }

    ExecutionProblem admit(const MovementCommand& command,
                           const MovementObservation& observation,
                           WorkContext& context) override {
        for (const auto& slot : slots_) {
            if (!context.work.consume(1))
                return failure(MovementStatus::workLimit);
            if (slot.registration_.protectedUntil()
                && slot.permit_->body.value == observation.body.value)
                return failure(MovementStatus::stale);
        }
        const auto revision = command.coordination();
        if (!revision)
            return {};
        auto* slot = find(revision->identity, &context.work);
        if (context.work.exhausted())
            return failure(MovementStatus::workLimit);
        if (!slot || !slot->permit_ || slot->permit_->revision != revision
            || slot->state() != CoordinationPermitState::offered)
            return failure(MovementStatus::stale);
        for (std::size_t i = 0; i < slot->peers_.size(); ++i) {
            if (!context.work.consume(1))
                return failure(MovementStatus::workLimit);
            const auto& peer = slot->peers_[i];
            const auto& proof = slot->permit_->peers[i];
            const auto current = peer.host.snapshot();
            const auto engaged = peer.execution.engagement();
            if (!engaged || current.source != peer.source || current.time != observation.time
                || current.owner != proof.execution || current.version != proof.observationVersion
                || engaged->observation().body.value != current.body.value
                || engaged->observation().source != current.source
                || engaged->observation().version != current.version
                || engaged->observation().time != current.time
                || engaged->observation().state != current.state
                || engaged->observation().owner != current.owner
                || engaged->receiptSequence() != proof.receiptSequence
                || engaged->remaining() < slot->permit_->duration)
                return failure(MovementStatus::stale);
        }
        const auto status = slot->registration_.commit(command, observation, context.work);
        return status == MovementStatus::ready ? ExecutionProblem{} : failure(status);
    }

    ExecutionProblem advance(const MovementCommand& command,
                             const MovementObservation& observation,
                             double next,
                             WorkContext& context) override {
        bool admitted = !command.coordination();
        // P slots, E active peer entries: O(P+E) charged checks, O(1) scratch.
        for (const auto& slot : slots_) {
            if (!context.work.consume(1))
                return failure(MovementStatus::workLimit);
            const auto deadline = slot.registration_.protectedUntil();
            if (!deadline)
                continue;
            const bool dependent = slot.permit_->body.value == observation.body.value;
            if (dependent) {
                if (!slot.registration_.matches(command, observation) || next > *deadline)
                    return failure(MovementStatus::stale);
                admitted = true;
            }
            for (std::size_t i = 0; i < slot.peers_.size(); ++i) {
                if (!context.work.consume(1))
                    return failure(MovementStatus::workLimit);
                const auto& peer = slot.peers_[i];
                const auto& proof = slot.permit_->peers[i];
                if (dependent) {
                    const auto observed = peer.host.snapshot();
                    if (observed.source != peer.source || observed.time != next)
                        return failure(MovementStatus::stale);
                } else if (proof.body.value == observation.body.value) {
                    const auto observed = slot.dependent_->snapshot();
                    if (observation.source != peer.source || observation.owner != proof.execution
                        || next > *deadline || observed.time != observation.time
                        || observed.source != slot.dependentSource_ || !observed.owner)
                        return failure(MovementStatus::stale);
                }
            }
        }
        return admitted ? ExecutionProblem{} : failure(MovementStatus::stale);
    }

    std::optional<double>
    protectUntil(const MovementObservation& observation) const noexcept override {
        std::optional<double> result;
        // Fixed capacity scan of P slots and E active peers. No allocation.
        for (const auto& slot : slots_)
            if (const auto deadline = slot.registration_.protectedUntil())
                for (const auto& proof : slot.permit_->peers)
                    if (proof.body.value == observation.body.value
                        && (!result || *deadline > *result))
                        result = deadline;
        return result;
    }

    const ForceStop* contingency(const MovementObservation& observation,
                                 std::optional<double> selected,
                                 WorkBudget& work) const noexcept override {
        const ForcePermitPeer* first = nullptr;
        for (const auto& slot : slots_) {
            if (!work.consume(1))
                return nullptr;
            if (!slot.registration_.protectedUntil())
                continue;
            for (std::size_t i = 0; i < slot.peers_.size(); ++i) {
                if (!work.consume(1))
                    return nullptr;
                if (slot.permit_->peers[i].body.value != observation.body.value)
                    continue;
                const auto& peer = slot.peers_[i];
                if (!peer.stop && !peer.window)
                    return nullptr; // This proof only covers nominal motion.
                if (!first || count(peer) < count(*first))
                    first = &peer;
            }
        }
        if (!first)
            return nullptr;
        // Enumerate the smallest set. For A of its branches, P slots and E
        // active peer entries with <= S alternatives, worst-case charged
        // O(A*(P+E*log(S+1))) work and O(1) scratch.
        for (std::size_t i = 0; i < count(*first); ++i) {
            if (!work.consume(1))
                return nullptr;
            const auto& branch = first->window ? first->window->branch(i) : *first->stop;
            const auto time = switchTime(branch);
            if (selected ? time != *selected : time < observation.time)
                continue;
            if (common(observation, branch, time, work))
                return &branch;
            if (work.exhausted())
                return nullptr;
        }
        return nullptr;
    }

    void completed(const MovementCommand& command,
                   const MovementObservation& observation) noexcept override {
        if (const auto revision = command.coordination())
            if (auto* slot = find(revision->identity);
                slot
                && slot->registration_.complete(
                    command, observation, positionTolerance_, velocityTolerance_))
                release(*slot);
    }

private:
    ForcePermitSlot* find(std::uint64_t identity, WorkBudget* work = nullptr) const noexcept {
        ForcePermitSlot* result = nullptr;
        for (auto& slot : slots_) {
            if (work && !work->consume(1))
                return nullptr;
            if (slot.identity_ == identity) {
                if (result)
                    return nullptr;
                result = &slot;
            }
        }
        return result;
    }
    static void release(ForcePermitSlot& slot) noexcept {
        slot.permit_.reset();
        slot.peers_ = {};
        slot.dependent_ = nullptr;
    }
    static ExecutionProblem failure(MovementStatus status) noexcept {
        return {ExecutionIssue::movementFailure, status};
    }
    static std::size_t count(const ForcePermitPeer& peer) noexcept {
        return peer.window ? peer.window->size() : 1;
    }
    static double switchTime(const ForceStop& stop) noexcept {
        const auto& description = stop.description();
        return description.observation.time + description.switchOffset;
    }
    bool common(const MovementObservation& observation,
                const ForceStop& branch,
                double time,
                WorkBudget& work) const noexcept {
        for (const auto& slot : slots_) {
            if (!work.consume(1))
                return false;
            const auto deadline = slot.registration_.protectedUntil();
            if (!deadline)
                continue;
            for (std::size_t i = 0; i < slot.peers_.size(); ++i) {
                if (!work.consume(1))
                    return false;
                if (slot.permit_->peers[i].body.value != observation.body.value)
                    continue;
                const auto& peer = slot.peers_[i];
                const auto* alternate =
                    peer.window ? peer.window->select(observation.time, time, work) : peer.stop;
                if (!alternate || switchTime(*alternate) != time
                    || alternate->description().revision != branch.description().revision
                    || *deadline
                           > branch.description().observation.time + branch.description().coverage)
                    return false;
            }
        }
        return true;
    }

    std::span<ForcePermitSlot> slots_;
    std::size_t maximumPeers_;
    double positionTolerance_, velocityTolerance_;
};
} // namespace rgn::studio::simulation
