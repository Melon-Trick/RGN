// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "group_proof.h"
#include "execution_proposal.h"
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

class BorrowedTrajectory final : public MovementTrajectory {
public:
    BorrowedTrajectory(RgnGroupStopBounds bounds,
                       void* user,
                       const MovementState& initial,
                       MovementState terminal,
                       double duration,
                       WorkBudget& work) noexcept
        : bounds_(bounds), user_(user), initial_(initial), terminal_(terminal), duration_(duration),
          work_(work) {}

    double duration() const noexcept override {
        return duration_;
    }

    MovementSampleResult sample(double elapsed) override {
        if (elapsed != 0 && elapsed != duration_)
            return {MovementStatus::unsupported, {}};
        const auto& endpoint = elapsed == 0 ? initial_ : terminal_;
        return {MovementStatus::ready,
                {endpoint.position,
                 endpoint.velocity,
                 {},
                 endpoint.hostState,
                 MovementSampleContact{endpoint.support}}};
    }

    MovementBoundsResult bounds(double begin, double end) override {
        if (!work_.consume(1))
            return {MovementStatus::workLimit, {}};
        const auto unset = std::numeric_limits<double>::quiet_NaN();
        RgnBounds output{{unset, unset, unset}, {unset, unset, unset}};
        uint64_t work{};
        const auto status =
            boundsStatus(bounds_(user_, begin, end, &output, work_.limit() - work_.used(), &work));
        if (!work_.consume(work))
            return {MovementStatus::workLimit, {}};
        if (status != MovementStatus::ready)
            return {status, {}};
        const auto low = vector(output.minimum);
        const auto high = vector(output.maximum);
        const auto box = Aabb::fromCorners(low, high);
        if (!box || box->minimum() != low || box->maximum() != high
            || (begin == 0 && box->classify(initial_.position) == PointRelation::outside)
            || (end == duration_ && box->classify(terminal_.position) == PointRelation::outside))
            return {MovementStatus::callbackFailure, {}};
        return {MovementStatus::ready, box};
    }

private:
    const RgnGroupStopBounds bounds_;
    void* const user_;
    const MovementState& initial_;
    const MovementState terminal_;
    const double duration_;
    WorkBudget& work_;
};

RgnStatus checkMember(const RgnGroupStopMember& member,
                      SourceRevision world,
                      double sampledAt,
                      double duration) noexcept {
    if (!std::isfinite(duration) || duration <= 0 || !std::isfinite(sampledAt))
        return rgnInvalid;
    const auto deadline = sampledAt + duration;
    if (!std::isfinite(deadline) || deadline - sampledAt != duration)
        return rgnNumericRange;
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
    if (duration >= engagement->remaining())
        return rgnUnsupported;
    const auto terminal = state(member.terminal);
    return terminal.position.finite() && terminal.velocity == Vec3{} ? rgnReady : rgnInvalid;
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
                                                context.work);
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
                                  context.work);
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
