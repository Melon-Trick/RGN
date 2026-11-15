// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "group_proof.h"
#include "execution_proposal.h"
#include <rgn/navigation/coordination.h>

namespace {
using namespace rgn;
using namespace rgn_java;

RgnStatus checkMember(const RgnGroupStartMember& member, SourceRevision world, double) noexcept {
    if (!member.sequence)
        return rgnInvalid;
    if (const auto status = access(member.plan); status != rgnReady)
        return status;
    const auto* pending = pendingExecution(*member.plan);
    if (!pending)
        return rgnAbsent;
    const auto& command = *pending;
    if (command.sequence() != member.sequence || command.execution() != revision(member.execution)
        || command.candidate().sourceRevision() != world
        || executionWorld(*member.plan).revision() != world)
        return rgnStale;
    const auto report = executionState(*member.plan);
    if (!report || report->phase != ExecutionPhase::awaitingReceipt || report->interruptionRequested
        || report->problem.issue != ExecutionIssue::none)
        return rgnRefused;
    return wire(checkCoordinatedStart(command));
}

RgnStatus prove(const CoordinationLimits& limits,
                std::span<const RgnGroupStartMember> members,
                const AvoidancePopulation& population,
                WorkContext& context) {
    // O(G) call-local conversion of authenticated C owners into borrowed views.
    // The common kernel owns model trajectories and continuous separation.
    // This conversion is charged to the existing aggregate PMR cap; no new grant.
    std::pmr::vector<CoordinatedStart> starts(&context.memory);
    starts.reserve(members.size());
    for (const auto& member : members) {
        const auto* steering = member.plan->steeringWorld();
        starts.push_back({member.actorIndex,
                          *pendingExecution(*member.plan),
                          member.trackingError,
                          steering ? std::optional{steering->steeringFrame()} : std::nullopt});
    }
    return wire(verifyCoordinatedStarts(population, starts, limits, context).status);
}
} // namespace

RgnStatus rgnVerifyGroupStartWithSnapshot(const RgnGroupProofInput* input,
                                          const RgnAvoidanceSnapshot* snapshot,
                                          const RgnGroupStartMember* members,
                                          uint64_t memberCount,
                                          RgnGroupStartReport* output) {
    return verifySnapshotProof(input, snapshot, members, memberCount, output, checkMember, prove);
}

RgnStatus rgnVerifyGroupStart(const RgnGroupStartInput* input,
                              const RgnGroupStartActor* actors,
                              uint64_t actorCount,
                              const RgnGroupStartMember* members,
                              uint64_t memberCount,
                              RgnGroupStartReport* output) {
    return verifyPopulationProof(
        input, actors, actorCount, members, memberCount, output, checkMember, prove);
}
