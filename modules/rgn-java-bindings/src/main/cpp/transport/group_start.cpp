// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "group_proof.h"
#include "execution_proposal.h"

namespace {
using namespace rgn;
using namespace rgn_java;

class CommandTrajectory final : public MovementTrajectory {
public:
    CommandTrajectory(const MovementCommand& command, WorkContext& context) noexcept
        : command_(command), context_(context) {}

    double duration() const noexcept override {
        return command_.candidate().request().duration;
    }

    MovementSampleResult sample(double elapsed) override {
        return query<MovementSampleResult>(
            [&] { return command_.model()->sample(command_.candidate(), elapsed, context_); });
    }

    MovementBoundsResult bounds(double begin, double end) override {
        return query<MovementBoundsResult>(
            [&] { return command_.model()->bounds(command_.candidate(), begin, end, context_); });
    }

private:
    template <class Result>
    Result query(auto operation) noexcept {
        if (!context_.work.consume(1))
            return {MovementStatus::workLimit, {}};
        try {
            return operation();
        } catch (const std::bad_alloc&) {
            return {MovementStatus::allocationFailure, {}};
        } catch (...) {
            return {MovementStatus::callbackFailure, {}};
        }
    }

    const MovementCommand& command_;
    WorkContext& context_;
};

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
    const auto& program = command.candidate().program();
    if (command.kind() != MovementCommandKind::begin || !command.releasesAtPhaseEnd()
        || command.coordination() || command.regionalRevision() || command.steeringBoundary()
        || program.initialVelocityChange != Vec3{} || program.terminalVelocityChange != Vec3{})
        return rgnUnsupported;
    if (!command.model() || command.model()->revision() != command.candidate().modelRevision())
        return rgnStale;
    if (command.before().owner || command.before().state != command.candidate().request().initial)
        return rgnRefused;
    return rgnReady;
}

RgnStatus prove(const CoordinationLimits& limits,
                std::span<const RgnGroupStartMember> members,
                const AvoidancePopulation& population,
                WorkContext& context) {
    // G trajectory and phase views take O(G) time and scratch. Each view
    // borrows its command. Continuous model bounds are charged separately.
    std::pmr::vector<CommandTrajectory> trajectories(&context.memory);
    std::pmr::vector<CoordinatedPhase> phases(&context.memory);
    trajectories.reserve(members.size());
    phases.reserve(members.size());
    const auto frame = population.source()->description().frame;
    for (const auto& member : members) {
        if (const auto* steering = member.plan->steeringWorld();
            steering && steering->steeringFrame() != frame)
            return rgnStale;
        const auto& command = *pendingExecution(*member.plan);
        auto& trajectory = trajectories.emplace_back(command, context);
        phases.push_back({member.actorIndex,
                          command.before(),
                          command.candidate(),
                          trajectory,
                          member.trackingError});
    }
    const auto result = verifyCoordinatedPhases(population, phases, limits, context);
    return wire(result.status);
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
