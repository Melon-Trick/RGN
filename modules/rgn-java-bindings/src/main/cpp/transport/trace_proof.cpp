// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "group_proof.h"
#include "execution_proposal.h"
#include <rgn/movement/endpoint_trajectory.h>
#include <limits>

namespace {
using namespace rgn;
using namespace rgn_java;

MovementStatus boundsStatus(RgnStatus status) noexcept {
    switch (status) {
        case rgnReady:
            return MovementStatus::ready;
        case rgnStale:
            return MovementStatus::stale;
        case rgnWorkLimit:
            return MovementStatus::workLimit;
        case rgnMissingData:
            return MovementStatus::missingData;
        case rgnUnsupported:
            return MovementStatus::unsupported;
        case rgnRefused:
            return MovementStatus::refused;
        default:
            return MovementStatus::callbackFailure;
    }
}

class BorrowedTrajectory final : public EndpointTrajectory {
public:
    BorrowedTrajectory(RgnGroupStopBounds bounds,
                       void* user,
                       const MovementState& initial,
                       MovementState terminal,
                       double duration,
                       WorkContext& context) noexcept
        : EndpointTrajectory(initial, terminal, duration, context), bounds_(bounds), user_(user) {}

private:
    MovementBoundsResult enclose(double begin, double end, WorkContext& context) override {
        const auto unset = std::numeric_limits<double>::quiet_NaN();
        RgnBounds output{{unset, unset, unset}, {unset, unset, unset}};
        uint64_t work{};
        const auto status = boundsStatus(
            bounds_(user_, begin, end, &output, context.work.limit() - context.work.used(), &work));
        if (!context.work.consume(work))
            return {MovementStatus::workLimit, {}};
        if (status != MovementStatus::ready)
            return {status, {}};
        const auto low = vector(output.minimum);
        const auto high = vector(output.maximum);
        const auto box = Aabb::fromCorners(low, high);
        // Reject noncanonical C coordinates before conversion; endpoint
        // enclosure, endpoint sampling and dispatch credits belong to the kernel.
        if (!box || box->minimum() != low || box->maximum() != high)
            return {MovementStatus::callbackFailure, {}};
        return {MovementStatus::ready, box};
    }
    const RgnGroupStopBounds bounds_;
    void* const user_;
};

RgnStatus checkMember(const RgnGroupStopMember& member,
                      SourceRevision world,
                      double sampledAt,
                      double duration) noexcept {
    if (!member.bounds || !member.receiptSequence || !valid(member.terminal))
        return rgnInvalid;
    if (member.receiptSequence == std::numeric_limits<uint64_t>::max())
        return rgnNumericRange;
    if (const auto status = access(member.plan); status != rgnReady)
        return status;
    if (member.plan->steeringWorld())
        return rgnUnsupported;
    if (!executionState(*member.plan))
        return rgnAbsent;
    const auto identity = revision(member.execution);
    // Keep the static owner's stale-key diagnostic even before it has an
    // applied receipt. A Session's active identity is verified on its engagement.
    if (executionWorld(*member.plan).revision() != world
        || (member.plan->execution && member.plan->execution->executionRevision() != identity))
        return rgnStale;
    const auto engagement = executionEngagement(*member.plan);
    if (!engagement)
        return rgnRefused;
    if (engagement->receiptSequence() != member.receiptSequence
        || engagement->observation().source != world || engagement->observation().owner != identity)
        return rgnStale;
    return wire(checkCoordinatedStop(*engagement, state(member.terminal), sampledAt, duration));
}

RgnStatus prove(const CoordinationLimits& limits,
                std::span<const RgnGroupStopMember> members,
                const AvoidancePopulation& population,
                double duration,
                WorkContext& context) {
    // G settled engagements and trace views take O(G) time and scratch.
    // Members borrow their bounds callbacks. Their interval work and the
    // continuous separation proof charge the same grant independently.
    std::pmr::vector<MovementEngagement> engagements(&context.memory);
    std::pmr::vector<BorrowedTrajectory> trajectories(&context.memory);
    std::pmr::vector<CoordinatedContinuation> continuations(&context.memory);
    engagements.reserve(members.size());
    trajectories.reserve(members.size());
    continuations.reserve(members.size());
    for (const auto& member : members) {
        const auto current = executionEngagement(*member.plan);
        if (!current || current->receiptSequence() != member.receiptSequence)
            return rgnStale;
        const auto& engagement = engagements.emplace_back(*current);
        auto& trace = trajectories.emplace_back(member.bounds,
                                                member.user,
                                                engagement.observation().state,
                                                state(member.terminal),
                                                duration,
                                                context);
        continuations.push_back({member.actorIndex, engagement, trace, member.trackingError});
    }
    return wire(verifyCoordinatedContinuations(population, continuations, limits, context).status);
}
} // namespace

RgnStatus rgnVerifyGroupStop(const RgnGroupStartInput* input,
                             const RgnGroupStartActor* actors,
                             uint64_t actorCount,
                             const RgnGroupStopMember* members,
                             uint64_t memberCount,
                             double duration,
                             RgnGroupStartReport* output) {
    return verifyPopulationProof(
        input,
        actors,
        actorCount,
        members,
        memberCount,
        output,
        [duration](const RgnGroupStopMember& member, SourceRevision world, double sampledAt) {
            return checkMember(member, world, sampledAt, duration);
        },
        [duration](const CoordinationLimits& limits,
                   auto group,
                   const AvoidancePopulation& population,
                   WorkContext& context) {
            return prove(limits, group, population, duration, context);
        });
}

RgnStatus rgnVerifyGroupStopWithSnapshot(const RgnGroupProofInput* input,
                                         const RgnAvoidanceSnapshot* snapshot,
                                         const RgnGroupStopMember* members,
                                         uint64_t memberCount,
                                         double duration,
                                         RgnGroupStartReport* output) {
    return verifySnapshotProof(
        input,
        snapshot,
        members,
        memberCount,
        output,
        [duration](const RgnGroupStopMember& member, SourceRevision world, double sampledAt) {
            return checkMember(member, world, sampledAt, duration);
        },
        [duration](const CoordinationLimits& limits,
                   auto group,
                   const AvoidancePopulation& population,
                   WorkContext& context) {
            return prove(limits, group, population, duration, context);
        });
}

namespace {
RgnStatus checkTrace(const RgnAvoidanceTrace& candidate, SourceRevision world, double) noexcept {
    if (!candidate.bounds || !valid(candidate.observation) || !valid(candidate.terminal)
        || !std::isfinite(candidate.duration) || candidate.duration <= 0)
        return rgnInvalid;
    return revision(candidate.observation.source) == world ? rgnReady : rgnStale;
}

RgnStatus proveTrace(const CoordinationLimits& settings,
                     std::span<const RgnAvoidanceTrace> candidates,
                     const AvoidancePopulation& population,
                     WorkContext& context) {
    const auto& candidate = candidates.front();
    const auto observed = observation(candidate.observation);
    BorrowedTrajectory trajectory(candidate.bounds,
                                  candidate.user,
                                  observed.state,
                                  state(candidate.terminal),
                                  candidate.duration,
                                  context);
    const AvoidanceTraceLimits limits{revision(candidate.frame),
                                      candidate.trackingError,
                                      settings.maximumNeighbors,
                                      settings.maximumScratchBytes,
                                      settings.maximumSubdivision};
    return wire(verifyAvoidanceTrace(
                    population, candidate.actorIndex, observed, trajectory, limits, context)
                    .status);
}
} // namespace

RgnStatus rgnVerifyAvoidanceTrace(const RgnGroupStartInput* input,
                                  const RgnGroupStartActor* actors,
                                  uint64_t actorCount,
                                  const RgnAvoidanceTrace* trace,
                                  RgnGroupStartReport* output) {
    return verifyPopulationProof<1>(
        input, actors, actorCount, trace, 1, output, checkTrace, proveTrace);
}

RgnStatus rgnVerifyAvoidanceTraceWithSnapshot(const RgnGroupProofInput* input,
                                              const RgnAvoidanceSnapshot* snapshot,
                                              const RgnAvoidanceTrace* trace,
                                              RgnGroupStartReport* output) {
    return verifySnapshotProof<1>(input, snapshot, trace, 1, output, checkTrace, proveTrace);
}
