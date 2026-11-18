// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "force_host.h"
#include <rgn/motion/coordination.h>
#include <rgn/navigation/coordination_permit.h>
#include <array>

namespace rgn::studio::simulation {
struct ForcePermitPeer {
    const ForceHost& host;
    const MovementExecution& execution;
    SourceRevision source;
    const ForceStop* stop{};
    const ForceStopWindow* window{};
};
// Immutable borrowed snapshot, retained through settlement like the offer.
struct ForceRegionalPeerProof {
    const AvoidancePopulation& population;
    CoordinationLimits limits;
    double trackingError;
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
    friend class ForceGroup;
    const std::uint64_t identity_;
    CoordinationPermitRegistration registration_;
    std::optional<MovementPhasePermit> permit_;
    std::span<const ForcePermitPeer> peers_;
    // One O(1) borrowed handle per slot. No allocation or population copy.
    const ForceRegionalPeerProof* regional_{};
    const ForceHost* dependent_{};
    SourceRevision dependentSource_{};
    std::optional<std::array<std::uint64_t, 2>> stopSequences_;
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
                         WorkBudget& work,
                         const ForceRegionalPeerProof* regional = nullptr) noexcept {
        auto* slot = find(permit.revision.identity, &work);
        if (work.exhausted())
            return MovementStatus::workLimit;
        if (!slot || peers.empty() || peers.size() != permit.peers.size()
            || !std::isfinite(positionTolerance_) || positionTolerance_ < 0
            || !std::isfinite(velocityTolerance_) || velocityTolerance_ < 0)
            return MovementStatus::invalidInput;
        if (peers.size() > maximumPeers_)
            return MovementStatus::phaseLimit;
        if (regional
            && (peers.size() != 1 || peers.front().stop || peers.front().window
                || !regional->population.source() || !std::isfinite(regional->trackingError)
                || regional->trackingError < 0))
            return MovementStatus::invalidInput;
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
            slot->regional_ = regional;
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

    bool settleRegionalStop(const MovementCommand& interrupt,
                            const MovementExecution& execution,
                            WorkBudget& work) noexcept {
        const auto revision = interrupt.coordination();
        auto* slot = revision ? find(revision->identity, &work) : nullptr;
        if (!slot || !slot->stopSequences_ || !work.consume(1)
            || execution.executionRevision() != interrupt.execution())
            return false;
        const auto& peer = slot->peers_.front();
        const auto held = peer.execution.stopped();
        const auto moved = execution.stopped();
        const auto& peerReceipt = peer.host.latestReceipt();
        const auto& moverReceipt = slot->dependent_->latestReceipt();
        const auto confirms = [](const ForceHost& host,
                                 const std::optional<ExecutionReceipt>& receipt,
                                 const std::optional<MovementObservation>& stopped,
                                 std::uint64_t sequence,
                                 SourceRevision owner) {
            return receipt && stopped && receipt->sequence == sequence
                   && receipt->execution == owner
                   && receipt->status == ExecutionReceiptStatus::applied
                   && receipt->problem.issue == ExecutionIssue::none && receipt->observation
                   && force_detail::sameObservation(*stopped, *receipt->observation)
                   && force_detail::sameObservation(*stopped, host.snapshot());
        };
        if (!confirms(peer.host,
                      peerReceipt,
                      held,
                      (*slot->stopSequences_)[0],
                      slot->permit_->peers.front().execution)
            || !confirms(*slot->dependent_,
                         moverReceipt,
                         moved,
                         (*slot->stopSequences_)[1],
                         interrupt.execution())
            || held->time != moved->time
            || !slot->registration_.completeInterruption(interrupt, *moverReceipt))
            return false;
        release(*slot);
        return true;
    }

    ExecutionProblem admit(const MovementCommand& command,
                           const MovementObservation& observation,
                           WorkContext& context) override {
        return admitImpl(command, observation, nullptr, context);
    }

    ExecutionProblem admitRegional(const MovementCommand& command,
                                   const MovementObservation& observation,
                                   MovementTrajectory& trace,
                                   WorkContext& context) override {
        return admitImpl(command, observation, &trace, context);
    }

private:
    friend class ForceGroup;

    MovementStatus verifyRegionalDetach(std::span<ForceHost* const> hosts,
                                        WorkBudget& work) const noexcept {
        // G hosts, P slots and E retained peer records. The slots remain
        // borrowed throughout admission. O(P+G*(P+E)) charged work,
        // O(1) scratch and no mutation, including on a refused offer.
        for (const auto& slot : slots_) {
            if (!work.consume(1))
                return MovementStatus::workLimit;
            if (!slot.permit_)
                continue;
            for (const auto* host : hosts) {
                if (!work.consume(1))
                    return MovementStatus::workLimit;
                if (slot.permit_->body.value == host->identity_.value)
                    return MovementStatus::refused;
                for (const auto& peer : slot.permit_->peers) {
                    if (!work.consume(1))
                        return MovementStatus::workLimit;
                    if (peer.body.value == host->identity_.value)
                        return MovementStatus::refused;
                }
            }
        }
        return MovementStatus::ready;
    }

    ExecutionProblem verifyRegionalStop(const ForceHost& waiting,
                                        const ForceHost& moving,
                                        const MovementCommand& interrupt,
                                        const MovementObservation& held,
                                        const MovementObservation& observed,
                                        MovementTrajectory& hold,
                                        MovementTrajectory& brake,
                                        const AvoidancePopulation& current,
                                        double deadline,
                                        WorkContext& context,
                                        ForcePermitSlot*& passage) {
        // O(P+E) charged checks for P slots and E active peer entries,
        // O(1) scratch. A pair cannot replace another live dependency.
        for (auto& slot : slots_) {
            if (!context.work.consume(1))
                return failure(MovementStatus::workLimit);
            const auto protectedUntil = slot.registration_.protectedUntil();
            if (!protectedUntil)
                continue;
            if (slot.dependent_ == &moving) {
                if (passage || slot.stopSequences_ || !slot.regional_ || slot.peers_.size() != 1
                    || &slot.peers_.front().host != &waiting
                    || held.owner != slot.permit_->peers.front().execution
                    || held.source != slot.peers_.front().source
                    || !slot.registration_.matches(interrupt, observed)
                    || deadline > *protectedUntil || !sameRegionalHold(slot, held))
                    return failure(MovementStatus::stale);
                passage = &slot;
            } else {
                if (slot.dependent_ == &waiting)
                    return failure(MovementStatus::refused);
                for (const auto& peer : slot.peers_) {
                    if (!context.work.consume(1))
                        return failure(MovementStatus::workLimit);
                    if (&peer.host == &waiting || &peer.host == &moving)
                        return failure(MovementStatus::refused);
                }
            }
        }
        const auto* source = current.source();
        if (!passage || !source || source->observations().size() != 2
            || source->description().frame != passage->permit_->frame)
            return failure(MovementStatus::stale);
        return verifyRegionalTraces(*passage, current, observed, held, brake, hold, context);
    }

    ExecutionProblem admitImpl(const MovementCommand& command,
                               const MovementObservation& observation,
                               MovementTrajectory* trace,
                               WorkContext& context) {
        for (const auto& slot : slots_) {
            if (!context.work.consume(1))
                return failure(MovementStatus::workLimit);
            if (slot.registration_.protectedUntil()
                && slot.permit_->body.value == observation.body.value)
                return failure(MovementStatus::stale);
        }
        const auto revision = command.coordination();
        if (!revision)
            return trace ? failure(MovementStatus::stale) : ExecutionProblem{};
        auto* slot = find(revision->identity, &context.work);
        if (context.work.exhausted())
            return failure(MovementStatus::workLimit);
        if (!slot || !slot->permit_ || slot->permit_->revision != revision
            || slot->state() != CoordinationPermitState::offered
            || bool(slot->regional_) != bool(trace))
            return failure(MovementStatus::stale);
        if (trace) {
            if (const auto checked = verifyRegional(*slot, observation, *trace, context);
                checked.issue != ExecutionIssue::none)
                return checked;
            // The proof is a callback boundary. Recheck the regional leases,
            // body and model before committing peer protection.
            if (slot->state() != CoordinationPermitState::offered || !slot->permit_
                || slot->permit_->revision != revision || !slot->dependent_
                || command.model()->revision() != command.candidate().modelRevision()
                || observation.source != command.candidate().sourceRevision())
                return failure(MovementStatus::stale);
            if (const auto problem = slot->dependent_->regionalCommandProblem(command);
                problem.issue != ExecutionIssue::none)
                return problem;
        }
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
                || engaged->remaining() < slot->permit_->duration
                || (trace && !peer.host.retainsRest(slot->permit_->duration)))
                return failure(MovementStatus::stale);
        }
        const auto status = slot->registration_.commit(command, observation, context.work);
        return status == MovementStatus::ready ? ExecutionProblem{} : failure(status);
    }

    static ExecutionProblem verifyRegional(const ForcePermitSlot& slot,
                                           const MovementObservation& dependent,
                                           MovementTrajectory& trace,
                                           WorkContext& context) noexcept {
        const auto proof = *slot.regional_;
        const auto* source = proof.population.source();
        const auto& description = source->description();
        const auto observations = source->observations();
        const auto permit = *slot.permit_;
        const auto& peer = slot.peers_.front().host;
        const auto observed = peer.snapshot();
        if (observations.size() != 2 || description.revision != permit.population
            || description.frame != permit.frame || description.sampledAt != dependent.time
            || observed.time != dependent.time || trace.duration() != permit.duration
            || !peer.retainsRest(permit.duration))
            return failure(MovementStatus::stale);
        ForceMotion rest{observed.state.position, {}, {}, {}, 0};
        ForceTrajectory hold(rest, 0, permit.duration);
        return verifyRegionalTraces(
            slot, proof.population, dependent, observed, trace, hold, context);
    }

    static ExecutionProblem verifyRegionalTraces(const ForcePermitSlot& slot,
                                                 const AvoidancePopulation& population,
                                                 const MovementObservation& dependent,
                                                 const MovementObservation& observed,
                                                 MovementTrajectory& trace,
                                                 MovementTrajectory& hold,
                                                 WorkContext& context) noexcept {
        const auto& proof = *slot.regional_;
        const auto index = population.source()->observations().front().observation.body.value
                                   == dependent.body.value
                               ? std::size_t{0}
                               : std::size_t{1};
        const CoordinatedTrace moving{index, dependent, trace, proof.trackingError},
            waiting{1 - index, observed, hold, slot.permit_->peers.front().trackingError};
        // Exactly two trace views, O(1) fixed metadata. The existing
        // continuous verifier charges subdivision and scratch to the grant.
        const std::array traces{index == 0 ? moving : waiting, index == 0 ? waiting : moving};
        const auto checked = verifyCoordinatedTraces(population, traces, proof.limits, context);
        return checked.status == MovementStatus::ready
                   ? ExecutionProblem{}
                   : ExecutionProblem{
                         ExecutionIssue::movementFailure, checked.status, checked.refusal};
    }

public:
    ExecutionProblem advance(const MovementCommand& command,
                             const MovementObservation& observation,
                             double next,
                             WorkContext& context,
                             const MovementObservation* preparedPeer = nullptr) override {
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
                if (preparedPeer
                    && (!slot.regional_ || slot.peers_.size() != 1
                        || preparedPeer->body.value != slot.permit_->peers.front().body.value
                        || (command.phaseFinal() && next != *deadline)))
                    return failure(MovementStatus::stale);
                admitted = true;
            }
            for (std::size_t i = 0; i < slot.peers_.size(); ++i) {
                if (!context.work.consume(1))
                    return failure(MovementStatus::workLimit);
                const auto& peer = slot.peers_[i];
                const auto& proof = slot.permit_->peers[i];
                if (dependent) {
                    const auto observed = preparedPeer ? *preparedPeer : peer.host.snapshot();
                    if (observed.source != peer.source || observed.time != next)
                        return failure(MovementStatus::stale);
                    if (!sameRegionalHold(slot, observed))
                        return {ExecutionIssue::deviation};
                } else if (proof.body.value == observation.body.value) {
                    const auto observed = slot.dependent_->snapshot();
                    if (preparedPeer
                        && (!slot.regional_ || preparedPeer->body.value != observed.body.value))
                        return failure(MovementStatus::stale);
                    if (observation.source != peer.source || observation.owner != proof.execution
                        || next > *deadline || observed.time != observation.time
                        || observed.source != slot.dependentSource_ || !observed.owner)
                        return failure(MovementStatus::stale);
                    if (!sameRegionalHold(slot, observation))
                        return {ExecutionIssue::deviation};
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
            if (const auto deadline = slot.registration_.protectedUntil()) {
                if (slot.stopSequences_ && slot.permit_->body.value == observation.body.value
                    && (!result || *deadline > *result))
                    result = deadline;
                for (const auto& proof : slot.permit_->peers)
                    if (proof.body.value == observation.body.value
                        && (!result || *deadline > *result))
                        result = deadline;
            }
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
                slot && !slot->stopSequences_
                && slot->registration_.complete(
                    command, observation, positionTolerance_, velocityTolerance_))
                release(*slot);
    }

private:
    static bool sameRegionalHold(const ForcePermitSlot& slot,
                                 const MovementObservation& observed) noexcept {
        if (!slot.regional_)
            return true;
        // Two immutable observations in this mode. The rest invariant costs
        // O(1) time and no scratch per step, in addition to the slot scan.
        const auto members = slot.regional_->population.source()->observations();
        return std::ranges::any_of(members, [&](const auto& member) {
            return member.observation.body.value == observed.body.value
                   && member.observation.state == observed.state;
        });
    }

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
        slot.regional_ = nullptr;
        slot.dependent_ = nullptr;
        slot.stopSequences_.reset();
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
