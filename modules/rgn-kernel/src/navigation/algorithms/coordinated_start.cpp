// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/coordination.h>
#include <rgn/support/quota_resource.h>
#include <vector>

namespace rgn {
namespace {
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
}

MovementStatus checkCoordinatedStart(const MovementCommand& command) noexcept {
    const auto& program = command.candidate().program();
    if (command.kind() != MovementCommandKind::begin || !command.releasesAtPhaseEnd()
        || command.coordination() || command.regionalRevision() || command.steeringBoundary()
        || program.initialVelocityChange != Vec3{} || program.terminalVelocityChange != Vec3{})
        return MovementStatus::unsupported;
    if (!command.model() || command.model()->revision() != command.candidate().modelRevision()
        || command.candidate().sourceRevision() != command.before().source)
        return MovementStatus::stale;
    if (command.before().owner || command.before().state != command.candidate().request().initial)
        return MovementStatus::refused;
    return MovementStatus::ready;
}

MovementBodyCheck verifyCoordinatedStarts(const AvoidancePopulation& population,
                                          std::span<const CoordinatedStart> members,
                                          const CoordinationLimits& limits,
                                          WorkContext& context) noexcept {
    const auto source =
        members.empty() ? SourceRevision{} : members.front().command.before().source;
    const auto finish = [&](MovementStatus status) {
        return MovementBodyCheck{
            status, MovementRefusal::none, MovementCoverage::wholeMovement, source};
    };
    if (members.size() < 2 || !population.source())
        return finish(MovementStatus::invalidInput);
    if (members.size() > limits.maximumMembers)
        return finish(MovementStatus::phaseLimit);
    const auto frame = population.source()->description().frame;
    for (const auto& member : members) {
        if (!context.work.consume(1))
            return finish(MovementStatus::workLimit);
        if (const auto checked = checkCoordinatedStart(member.command);
            checked != MovementStatus::ready)
            return finish(checked);
        if (member.steeringFrame && *member.steeringFrame != frame)
            return finish(MovementStatus::stale);
    }
    // For G commands, materialize O(G) non-owning trajectory/phase views with
    // two exact reservations and no command/model copies. O(G) setup time;
    // model callbacks and the existing continuous sweep have separate costs.
    // Views and sweep scratch share this cap and the original work grant.
    // No retained memory, host actuation, authority or receipt is created.
    QuotaResource memory(limits.maximumScratchBytes, context.memory);
    WorkContext proof{context.work, memory};
    try {
        std::pmr::vector<CommandTrajectory> trajectories(&memory);
        std::pmr::vector<CoordinatedPhase> phases(&memory);
        trajectories.reserve(members.size());
        phases.reserve(members.size());
        for (const auto& member : members) {
            const auto& command = member.command;
            auto& trajectory = trajectories.emplace_back(command, proof);
            phases.push_back({member.neighborIndex,
                              command.before(),
                              command.candidate(),
                              trajectory,
                              member.trackingError});
        }
        const auto result = verifyCoordinatedPhases(population, phases, limits, proof);
        if (context.work.exhausted())
            return finish(MovementStatus::workLimit);
        if (memory.exhausted())
            return finish(MovementStatus::memoryLimit);
        return result;
    } catch (const std::bad_alloc&) {
        return finish(memory.exhausted() ? MovementStatus::memoryLimit
                                         : MovementStatus::allocationFailure);
    } catch (...) {
        return finish(MovementStatus::callbackFailure);
    }
}
}
