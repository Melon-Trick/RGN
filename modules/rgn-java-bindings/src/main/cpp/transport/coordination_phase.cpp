// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "avoidance_snapshot.h"
#include "execution_proposal.h"
#include "plan.h"
#include <rgn/support/quota_resource.h>
#include <cmath>

namespace {
using namespace rgn;
using namespace rgn_java;

RgnStatus proposeWithPermit(RgnPlan* plan,
                            const RgnObservation* observed,
                            double step,
                            AvoidancePhaseInput avoidance,
                            const RgnPhasePermitInput& input,
                            RgnExecutionProposalDetails& details,
                            RgnRevision* steeringBoundary,
                            RgnExecutionReport* report) {
    if (!input.peers || !input.peerCount || !input.revision.identity || !input.revision.revision
        || !input.body || !input.observationVersion || !std::isfinite(input.sampledAt)
        || !std::isfinite(input.duration) || input.duration <= 0)
        return rgnInvalid;
    const auto& source = *avoidance.population.source();
    if (revision(input.population) != source.description().revision
        || revision(input.frame) != source.description().frame || input.body != observed->body
        || input.observationVersion != observed->version || input.sampledAt != observed->time)
        return rgnStale;
    // For P peers, O(P) conversion work and scratch. Reserve each array
    // once before borrowing elements. Native phase checks and sweeps consume
    // the separate execution grant; conversion retains no model references.
    constexpr auto bytesPerPeer =
        sizeof(MovementEngagement) + sizeof(AvoidanceCommitment) + sizeof(MovementPhasePeer);
    if (input.peerCount >= source.observations().size())
        return rgnInvalid;
    if (input.maximumBytes > SIZE_MAX || input.peerCount > input.maximumBytes / bytesPerPeer
        || input.peerCount > static_cast<uint64_t>(PTRDIFF_MAX) / sizeof(RgnPhasePermitPeer))
        return rgnMemoryLimit;
    WorkBudget work(input.work);
    QuotaResource memory(input.maximumBytes, *std::pmr::new_delete_resource());
    struct ReportConversion {
        const WorkBudget& work;
        const QuotaResource& memory;
        RgnExecutionProposalDetails& details;
        ~ReportConversion() {
            details.conversionWork = work.used();
            details.conversionPeakBytes = memory.peak();
        }
    } conversion{work, memory, details};
    if (!work.consume(input.peerCount))
        return rgnWorkLimit;

    try {
        std::pmr::vector<MovementEngagement> engagements(&memory);
        std::pmr::vector<AvoidanceCommitment> commitments(&memory);
        std::pmr::vector<MovementPhasePeer> peers(&memory);
        engagements.reserve(input.peerCount);
        commitments.reserve(input.peerCount);
        peers.reserve(input.peerCount);
        std::optional<uint64_t> previous;
        for (const auto& peer : std::span(input.peers, input.peerCount)) {
            if (peer.owner == plan || peer.actorIndex == avoidance.selfIndex
                || peer.actorIndex >= source.observations().size()
                || (previous && peer.actorIndex <= *previous) || !std::isfinite(peer.trackingError)
                || peer.trackingError < 0 || !peer.execution.identity || !peer.execution.revision)
                return rgnInvalid;
            if (const auto status = access(peer.owner); status != rgnReady)
                return status;
            auto engagement = executionEngagement(*peer.owner);
            if (!engagement)
                return rgnStale;
            const auto& applied = engagement->observation();
            const auto execution = revision(peer.execution);
            if (applied.owner != execution || applied.body.value != peer.body
                || applied.version != peer.observationVersion
                || engagement->receiptSequence() != peer.receiptSequence)
                return rgnStale;
            auto& owned = engagements.emplace_back(std::move(*engagement));
            commitments.push_back({peer.actorIndex, owned, peer.trackingError});
            peers.push_back({{peer.body},
                             execution,
                             peer.observationVersion,
                             peer.receiptSequence,
                             peer.trackingError});
            previous = peer.actorIndex;
        }
        const MovementPhasePermit permit{revision(input.revision),
                                         revision(input.population),
                                         revision(input.frame),
                                         {input.body},
                                         input.observationVersion,
                                         input.sampledAt,
                                         input.duration,
                                         peers};
        avoidance.commitments = commitments;
        avoidance.permit = &permit;
        return proposeExecution(plan,
                                observed,
                                step,
                                &avoidance,
                                &details.command,
                                report,
                                &details.coordination,
                                steeringBoundary);
    } catch (const std::bad_alloc&) {
        return memory.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

RgnStatus decodeAvoidance(const RgnAvoidanceAttempt& input,
                          const AvoidancePopulation*& population) {
    if (input.reserved || input.selfHullCoversPhase > 1 || input.selfIndex > SIZE_MAX)
        return rgnInvalid;
    return borrowPopulation(input.snapshot, population);
}

AvoidancePhaseInput makeAvoidance(const RgnAvoidanceAttempt& input,
                                  const AvoidancePopulation& population) noexcept {
    const auto* plane = input.velocityPlane;
    return {population,
            input.selfIndex,
            {},
            nullptr,
            input.selfHullCoversPhase != 0,
            plane ? std::optional{AvoidanceVelocityPlane{
                        vector(plane->normal), plane->offset, plane->maximumResidual}}
                  : std::nullopt};
}
} // namespace

RgnStatus rgnExecutionProposeDetailed(RgnPlan* plan,
                                      const RgnObservation* observed,
                                      double step,
                                      const RgnAvoidanceAttempt* attempt,
                                      RgnExecutionProposalDetails* details,
                                      RgnExecutionReport* report) {
    return rgnExecutionProposeWithBoundary(plan, observed, step, attempt, details, nullptr, report);
}

RgnStatus rgnExecutionProposeWithBoundary(RgnPlan* plan,
                                          const RgnObservation* observed,
                                          double step,
                                          const RgnAvoidanceAttempt* attempt,
                                          RgnExecutionProposalDetails* details,
                                          RgnRevision* steeringBoundary,
                                          RgnExecutionReport* report) {
    if (steeringBoundary)
        *steeringBoundary = {};
    if (!details)
        return rgnInvalid;
    *details = {};
    if (!attempt)
        return proposeExecution(plan,
                                observed,
                                step,
                                nullptr,
                                &details->command,
                                report,
                                &details->coordination,
                                steeringBoundary);
    const AvoidancePopulation* population{};
    if (const auto status = decodeAvoidance(*attempt, population); status != rgnReady)
        return status;
    const auto avoidance = makeAvoidance(*attempt, *population);
    if (!attempt->permit)
        return proposeExecution(plan,
                                observed,
                                step,
                                &avoidance,
                                &details->command,
                                report,
                                &details->coordination,
                                steeringBoundary);
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!observed || !valid(*observed) || !report)
        return rgnInvalid;
    return proposeWithPermit(
        plan, observed, step, avoidance, *attempt->permit, *details, steeringBoundary, report);
}

RgnStatus rgnExecutionProposeAvoiding(RgnPlan* plan,
                                      const RgnObservation* observed,
                                      double step,
                                      const RgnAvoidanceSnapshot* snapshot,
                                      uint64_t selfIndex,
                                      uint32_t selfHullCoversPhase,
                                      const RgnAvoidanceVelocityPlane* plane,
                                      RgnExecutionCommand* command,
                                      RgnExecutionReport* report) {
    const RgnAvoidanceAttempt input{snapshot, plane, nullptr, selfIndex, selfHullCoversPhase, 0};
    const AvoidancePopulation* population{};
    if (const auto status = decodeAvoidance(input, population); status != rgnReady)
        return status;
    const auto avoidance = makeAvoidance(input, *population);
    return proposeExecution(plan, observed, step, &avoidance, command, report);
}
