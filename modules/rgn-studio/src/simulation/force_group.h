// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "force_host.h"
#include <rgn/motion/coordination.h>
#include <type_traits>
#include <vector>

namespace rgn::studio::simulation {
struct ForceGroupCommand {
    const MovementCommand& command;
    std::size_t neighborIndex;
    double trackingError;
};

// Serialized simulation only. The bound hosts and immutable host list outlive
// the calls. World, contact and model callbacks are read-only/non-reentrant.
// No observer sees intermediate publications. Each ForceHost caches its own
// actual receipt; callers reconcile separately without another physical step.
class ForceGroup {
    static_assert(std::is_nothrow_move_assignable_v<ForceHost::State>);

public:
    explicit ForceGroup(CoordinationLimits limits) : limits_(limits) {}
    ForceGroup(const ForceGroup&) = delete;
    ForceGroup& operator=(const ForceGroup&) = delete;

    bool bind(std::span<ForceHost* const> hosts) noexcept {
        if (!hosts_.empty() || hosts.size() < 2 || hosts.size() > limits_.maximumMembers)
            return false;
        for (const auto* host : hosts)
            if (!host || host->group_ != this || host->coordination_)
                return false;
        hosts_ = hosts;
        return true;
    }

    ExecutionProblem apply(std::span<const ForceGroupCommand> commands,
                           std::span<std::byte> scratch,
                           WorkBudget& work,
                           const AvoidancePopulation* population = nullptr) {
        if (commands.size() != hosts_.size() || commands.size() < 2)
            return {ExecutionIssue::invalidInput};
        const auto& first = commands.front().command;
        const bool starting = first.kind() == MovementCommandKind::begin;
        if ((!starting && first.kind() != MovementCommandKind::advance)
            || starting != bool(population))
            return unsupported();
        bool repeated = true;
        for (std::size_t i = 0; i < commands.size(); ++i) {
            if (!work.consume(1))
                return failure(MovementStatus::workLimit);
            const auto& entry = commands[i];
            const auto& command = entry.command;
            if (command.before().body.value != hosts_[i]->identity_.value
                || (i && entry.neighborIndex <= commands[i - 1].neighborIndex)
                || command.kind() != first.kind() || !command.releasesAtPhaseEnd()
                || command.before().time != first.before().time || command.begin() != first.begin()
                || command.end() != first.end()
                || command.candidate().request().duration != first.candidate().request().duration
                || command.coordination())
                return {ExecutionIssue::invalidInput};
            const auto& program = command.candidate().program();
            if (program.initialVelocityChange != Vec3{} || program.terminalVelocityChange != Vec3{}
                || program.contact == MovementContact::takeoffAndLanding)
                return unsupported();
            const auto& receipt = hosts_[i]->state_.receipt;
            repeated = repeated && receipt && receipt->status == ExecutionReceiptStatus::applied
                       && receipt->execution == command.execution()
                       && receipt->sequence == command.sequence();
        }
        if (repeated)
            return {};

        std::pmr::monotonic_buffer_resource memory(
            scratch.data(), scratch.size(), std::pmr::null_memory_resource());
        WorkContext context{work, memory};
        try {
            // G staged fixed-size host states, O(G) copy/storage per tick.
            // The original host effect path runs on each copy. No quadratic
            // retained plans, hidden heap fallback or callback during publish.
            std::pmr::vector<ForceHost> staged(&memory);
            staged.reserve(hosts_.size());
            for (std::size_t i = 0; i < hosts_.size(); ++i) {
                if (!work.consume(1))
                    return failure(MovementStatus::workLimit);
                const auto& command = commands[i].command;
                const auto& host = *hosts_[i];
                if (!matches(host, command))
                    return {ExecutionIssue::staleObservation};
                for (std::size_t j = 0; j < i; ++j) {
                    if (!work.consume(1))
                        return failure(MovementStatus::workLimit);
                    if (hosts_[j]->identity_.value == host.identity_.value)
                        return {ExecutionIssue::invalidInput};
                }
                auto& shadow = staged.emplace_back(host);
                shadow.group_ = nullptr;
                const auto receipt = shadow.submit(command, context);
                if (receipt.status != ExecutionReceiptStatus::applied
                    || receipt.problem.issue != ExecutionIssue::none)
                    return receipt.problem.issue == ExecutionIssue::none
                               ? ExecutionProblem{ExecutionIssue::declined}
                               : receipt.problem;
                if (shadow.state_.clock != staged.front().state_.clock)
                    return {ExecutionIssue::invalidInput};
            }
            if (starting) {
                const auto checked = verifyStart(commands, staged, *population, context);
                if (checked.issue != ExecutionIssue::none)
                    return checked;
            }
            for (std::size_t i = 0; i < hosts_.size(); ++i) {
                if (!work.consume(1))
                    return failure(MovementStatus::workLimit);
                if (!matches(*hosts_[i], commands[i].command))
                    return {ExecutionIssue::staleObservation};
            }
            for (std::size_t i = 0; i < hosts_.size(); ++i) {
                auto& host = *hosts_[i];
                auto& shadow = staged[i];
                host.state_ = std::move(shadow.state_);
                host.appliedCommands = shadow.appliedCommands;
                host.physicsSteps = shadow.physicsSteps;
                host.normalContacts = shadow.normalContacts;
            }
            return {};
        } catch (const std::bad_alloc&) {
            return failure(MovementStatus::memoryLimit);
        } catch (...) {
            return failure(MovementStatus::callbackFailure);
        }
    }

private:
    static ExecutionProblem failure(MovementStatus status) {
        return {ExecutionIssue::movementFailure, status};
    }
    static ExecutionProblem unsupported() {
        return {ExecutionIssue::movementFailure,
                MovementStatus::unsupported,
                MovementRefusal::capability};
    }
    static bool matches(const ForceHost& host, const MovementCommand& command) {
        const auto current = host.snapshot();
        const auto& before = command.before();
        if (command.kind() == MovementCommandKind::advance) {
            const auto& receipt = host.state_.receipt;
            if (!host.state_.active || host.state_.active->model() != command.model() || !receipt
                || receipt->status != ExecutionReceiptStatus::applied || !receipt->observation
                || receipt->observation->version != current.version
                || receipt->execution != command.execution())
                return false;
        }
        return current.source == before.source
               && current.source == command.candidate().sourceRevision()
               && current.version == before.version
               && current.version != std::numeric_limits<std::uint64_t>::max()
               && current.time == before.time && current.owner == before.owner
               && current.state == before.state
               && command.model()->revision() == command.candidate().modelRevision();
    }
    ExecutionProblem verifyStart(std::span<const ForceGroupCommand> commands,
                                 std::span<ForceHost> staged,
                                 const AvoidancePopulation& population,
                                 WorkContext& context) const {
        std::pmr::vector<ForceTrajectory> paths(&context.memory);
        std::pmr::vector<CoordinatedPhase> phases(&context.memory);
        paths.reserve(staged.size());
        phases.reserve(staged.size());
        for (std::size_t i = 0; i < staged.size(); ++i) {
            if (!context.work.consume(1))
                return failure(MovementStatus::workLimit);
            auto& host = staged[i];
            const auto& entry = commands[i];
            const auto& candidate = entry.command.candidate();
            auto& path = paths.emplace_back(host.state_.motion, 0, candidate.request().duration);
            if (!host.checkTrace(path, &candidate, context))
                return host.state_.lastPhysicsProblem;
            phases.push_back({entry.neighborIndex,
                              entry.command.before(),
                              candidate,
                              path,
                              entry.trackingError});
        }
        const auto checked = verifyCoordinatedPhases(population, phases, limits_, context);
        if (checked.status == MovementStatus::ready)
            return {};
        return {ExecutionIssue::movementFailure, checked.status, checked.refusal};
    }

    const CoordinationLimits limits_;
    std::span<ForceHost* const> hosts_;
};
} // namespace rgn::studio::simulation
