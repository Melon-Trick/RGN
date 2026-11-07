// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include <rgn/motion/coordination.h>
#include <rgn/support/quota_resource.h>
#include <cmath>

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

RgnStatus neighborStatus(NeighborStatus status) noexcept {
    using enum NeighborStatus;
    switch (status) {
        case ready:
            return rgnReady;
        case stale:
            return rgnStale;
        case missingCoverage:
            return rgnMissingData;
        case workLimit:
            return rgnWorkLimit;
        case actorLimit:
        case memoryLimit:
        case outputLimit:
            return rgnMemoryLimit;
        case allocationFailure:
            return rgnAllocationFailure;
        case resourceFailure:
            return rgnNativeFailure;
        case numericRange:
            return rgnNumericRange;
        case invalidInput:
        case invalidSettings:
        case incompatibleFrame:
        case duplicateBody:
            return rgnInvalid;
    }
    return rgnNativeFailure;
}

RgnStatus checkMember(const RgnGroupStartMember& member, SourceRevision world) noexcept {
    if (const auto status = access(member.plan); status != rgnReady)
        return status;
    const auto& owner = member.plan->execution;
    if (!owner || !owner->pending())
        return rgnAbsent;
    const auto& command = *owner->pending();
    if (command.sequence() != member.sequence || command.execution() != revision(member.execution)
        || command.candidate().sourceRevision() != world || member.plan->world.revision() != world)
        return rgnStale;
    const auto report = owner->report();
    if (report.phase != ExecutionPhase::awaitingReceipt || report.interruptionRequested
        || report.problem.issue != ExecutionIssue::none)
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

RgnStatus prove(const RgnGroupStartInput& input,
                std::span<const RgnGroupStartActor> actors,
                std::span<const RgnGroupStartMember> members,
                const Aabb& coverage,
                WorkContext& context) {
    // O(A + G) conversion for A snapshot actors and G group members. The
    // temporary records and immutable index use one enclosing quota. The G
    // trajectories borrow commands and share the grant, without sample tables.
    // Index construction and continuous pair/external proofs charge separately.
    std::pmr::vector<NeighborObservation> observed(&context.memory);
    observed.reserve(actors.size());
    const auto world = revision(input.world);
    for (const auto& actor : actors) {
        const auto box =
            Aabb::fromCorners(vector(actor.envelope.minimum), vector(actor.envelope.maximum));
        if (!box || actor.hasVelocity > 1 || actor.reserved || !valid(actor.observation))
            return rgnInvalid;
        if (revision(actor.observation.source) != world)
            return rgnStale;
        observed.push_back({observation(actor.observation),
                            *box,
                            actor.hasVelocity ? NeighborKnowledge::linearVelocity
                                              : NeighborKnowledge::positionOnly,
                            {}});
    }
    const auto snapshot = NeighborPopulationBuilder().observations(observed).build(
        {revision(input.population),
         revision(input.frame),
         input.sampledAt,
         input.validUntil,
         coverage},
        {input.maximumActors, input.maximumLeafActors, input.maximumBytes},
        context.work,
        context.memory);
    if (!snapshot.source)
        return neighborStatus(snapshot.status);

    // This path uses only continuous separation. The shared ORCA population
    // requires a nonzero side axis and nonnegative solver fields structurally.
    const auto population = AvoidancePopulation::prepare(snapshot.source,
                                                         {input.horizon,
                                                          input.maximumActorSpeed,
                                                          input.maximumActorRadius,
                                                          input.clearance,
                                                          {1, 0, 0},
                                                          0,
                                                          0,
                                                          0},
                                                         context.work);
    if (!population.population)
        return neighborStatus(population.status);

    std::pmr::vector<CommandTrajectory> trajectories(&context.memory);
    std::pmr::vector<CoordinatedPhase> phases(&context.memory);
    trajectories.reserve(members.size());
    phases.reserve(members.size());
    for (const auto& member : members) {
        const auto& command = *member.plan->execution->pending();
        auto& trajectory = trajectories.emplace_back(command, context);
        phases.push_back({member.actorIndex,
                          command.before(),
                          command.candidate(),
                          trajectory,
                          member.trackingError});
    }
    const auto result = verifyCoordinatedPhases(*population.population,
                                                phases,
                                                {input.maximumMembers,
                                                 input.maximumNeighbors,
                                                 input.maximumBytes,
                                                 input.maximumSubdivision},
                                                context);
    return wire(result.status);
}
} // namespace

RgnStatus rgnVerifyGroupStart(const RgnGroupStartInput* input,
                              const RgnGroupStartActor* actors,
                              uint64_t actorCount,
                              const RgnGroupStartMember* members,
                              uint64_t memberCount,
                              RgnGroupStartReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (!input || input->reserved || !actors || !members || memberCount < 2
        || actorCount < memberCount || !input->world.identity || !input->world.revision)
        return output->status = rgnInvalid;
    if (actorCount > input->maximumActors || memberCount > input->maximumMembers
        || actorCount > input->maximumBytes / sizeof(NeighborObservation)
        || actorCount > input->maximumBytes / sizeof(RgnGroupStartActor)
        || memberCount > (input->maximumBytes - actorCount * sizeof(RgnGroupStartActor))
                             / sizeof(RgnGroupStartMember))
        return output->status = rgnMemoryLimit;

    const auto coverage =
        Aabb::fromCorners(vector(input->coverage.minimum), vector(input->coverage.maximum));
    if (!coverage)
        return output->status = rgnInvalid;

    WorkBudget work(input->work);
    QuotaResource memory(input->maximumBytes, *std::pmr::new_delete_resource());
    const auto finish = [&](RgnStatus status) {
        if (work.exhausted())
            status = rgnWorkLimit;
        else if (memory.exhausted())
            status = rgnMemoryLimit;
        else if (memory.allocationFailed())
            status = rgnAllocationFailure;
        *output = {work.used(), memory.peak(), status, 0};
        return status;
    };
    if (!work.consume(actorCount) || !work.consume(memberCount))
        return finish(rgnWorkLimit);
    const auto world = revision(input->world);
    const std::span group(members, memberCount);
    std::optional<uint64_t> previous;
    for (const auto& member : group) {
        if (member.actorIndex >= actorCount || (previous && member.actorIndex <= *previous)
            || !std::isfinite(member.trackingError) || member.trackingError < 0 || !member.sequence)
            return finish(rgnInvalid);
        if (const auto status = checkMember(member, world); status != rgnReady)
            return finish(status);
        previous = member.actorIndex;
    }

    const CallGuard call;
    WorkContext context{work, memory};
    try {
        return finish(prove(*input, {actors, actorCount}, group, *coverage, context));
    } catch (const std::bad_alloc&) {
        return finish(rgnAllocationFailure);
    } catch (...) {
        return finish(rgnNativeFailure);
    }
}
