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
struct ForceGroupStep {
    double begin, end; // Phase-local times shared by every member.
    friend bool operator==(const ForceGroupStep&, const ForceGroupStep&) = default;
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
                           const AvoidancePopulation* population = nullptr,
                           std::optional<ForceGroupStep> continuation = {}) {
        if (const auto problem = validateMembers(commands, work);
            problem.issue != ExecutionIssue::none)
            return problem;
        const auto& first = commands.front().command;
        const bool starting = first.kind() == MovementCommandKind::begin;
        if ((!starting && first.kind() != MovementCommandKind::advance
             && first.kind() != MovementCommandKind::interrupt)
            || starting != bool(population) || (starting && continuation)
            || (first.kind() == MovementCommandKind::interrupt && !continuation))
            return unsupported();
        const auto duration = first.candidate().request().duration;
        const auto step =
            starting
                ? std::nullopt
                : std::optional(continuation.value_or(ForceGroupStep{first.begin(), first.end()}));
        if (step
            && (!std::isfinite(step->begin) || !std::isfinite(step->end) || step->begin < 0
                || step->end <= step->begin || step->end > duration))
            return {ExecutionIssue::invalidInput};
        bool repeated = lastStep_ == step;
        for (std::size_t i = 0; i < commands.size(); ++i) {
            if (!work.consume(1))
                return failure(MovementStatus::workLimit);
            const auto& command = commands[i].command;
            const auto kind = command.kind();
            const bool fits =
                starting ? kind == MovementCommandKind::begin
                         : (kind == MovementCommandKind::advance && command.begin() == step->begin
                            && command.end() == step->end)
                               || (kind == MovementCommandKind::interrupt && continuation);
            if (!fits || !command.releasesAtPhaseEnd()
                || command.candidate().request().duration != duration || command.coordination())
                return {ExecutionIssue::invalidInput};
            const auto& program = command.candidate().program();
            if (program.initialVelocityChange != Vec3{} || program.terminalVelocityChange != Vec3{}
                || program.contact == MovementContact::takeoffAndLanding)
                return unsupported();
            const auto& receipt = hosts_[i]->state_.receipt;
            repeated = repeated && sameReceipt(receipt, command)
                       && receipt->problem.issue == ExecutionIssue::none
                       && (receipt->status == ExecutionReceiptStatus::applied
                           || (kind == MovementCommandKind::interrupt
                               && receipt->status == ExecutionReceiptStatus::unknown));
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
            const auto clock = hosts_.front()->state_.clock;
            for (std::size_t i = 0; i < hosts_.size(); ++i) {
                if (!work.consume(1))
                    return failure(MovementStatus::workLimit);
                const auto& command = commands[i].command;
                const auto& host = *hosts_[i];
                if (!matches(host, command, clock, step))
                    return {ExecutionIssue::staleObservation};
                auto& shadow = staged.emplace_back(host);
                shadow.group_ = nullptr;
                const auto prepared = stage(shadow, command, step, context);
                if (prepared.issue != ExecutionIssue::none)
                    return prepared;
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
                if (!matches(*hosts_[i], commands[i].command, clock, step))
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
            lastStep_ = step;
            return {};
        } catch (const std::bad_alloc&) {
            return failure(MovementStatus::memoryLimit);
        } catch (...) {
            return failure(MovementStatus::callbackFailure);
        }
    }

    // Explicitly settle a departure without physical effects. A failed apply
    // remains retryable until this publishes terminal declined receipts.
    ExecutionProblem abandon(std::span<const ForceGroupCommand> commands,
                             std::span<std::byte> scratch,
                             WorkBudget& work) {
        if (const auto problem = validateMembers(commands, work);
            problem.issue != ExecutionIssue::none)
            return problem;
        bool repeated = true;
        for (std::size_t i = 0; i < commands.size(); ++i) {
            if (!work.consume(1))
                return failure(MovementStatus::workLimit);
            const auto& command = commands[i].command;
            if (command.kind() != MovementCommandKind::begin || command.sequence() != 1
                || command.before().owner || command.coordination())
                return {ExecutionIssue::invalidInput};
            const auto& receipt = hosts_[i]->state_.receipt;
            repeated = repeated && sameReceipt(receipt, command)
                       && receipt->status == ExecutionReceiptStatus::declined;
        }
        if (repeated)
            return {};
        std::pmr::monotonic_buffer_resource memory(
            scratch.data(), scratch.size(), std::pmr::null_memory_resource());
        try {
            // G observations and receipts, O(G) scratch and work after
            // member validation. The latest settled version is O(1) per
            // host and rejects replays without an execution-ID history.
            std::pmr::vector<ExecutionReceipt> receipts(&memory);
            receipts.reserve(hosts_.size());
            for (std::size_t i = 0; i < hosts_.size(); ++i) {
                if (!work.consume(1))
                    return failure(MovementStatus::workLimit);
                const auto& command = commands[i].command;
                const auto& host = *hosts_[i];
                auto observed = host.snapshot();
                if (observed.owner || host.state_.active || host.state_.stop
                    || command.before().version <= host.state_.settledBeginVersion
                    || observed.version < command.before().version
                    || observed.time < command.before().time)
                    return {ExecutionIssue::staleObservation};
                if (observed.version == std::numeric_limits<std::uint64_t>::max())
                    return failure(MovementStatus::numericRange);
                ++observed.version;
                receipts.push_back({command.execution(),
                                    command.sequence(),
                                    ExecutionReceiptStatus::declined,
                                    {ExecutionIssue::declined},
                                    observed});
            }
            for (std::size_t i = 0; i < hosts_.size(); ++i) {
                auto& state = hosts_[i]->state_;
                state.settledBeginVersion = commands[i].command.before().version;
                state.lastSequence = commands[i].command.sequence();
                state.version = receipts[i].observation->version;
                state.receipt = receipts[i];
            }
            return {};
        } catch (const std::bad_alloc&) {
            return failure(MovementStatus::memoryLimit);
        }
    }

private:
    ExecutionProblem validateMembers(std::span<const ForceGroupCommand> commands,
                                     WorkBudget& work) const {
        if (commands.size() != hosts_.size() || commands.size() < 2)
            return {ExecutionIssue::invalidInput};
        // G members under the bound grant. O(G²) charged comparisons, O(1)
        // scratch. Body IDs can have any order in the population snapshot.
        for (std::size_t i = 0; i < commands.size(); ++i) {
            if (!work.consume(1))
                return failure(MovementStatus::workLimit);
            const auto& entry = commands[i];
            if (entry.command.before().body.value != hosts_[i]->identity_.value
                || (i && entry.neighborIndex <= commands[i - 1].neighborIndex))
                return {ExecutionIssue::invalidInput};
            for (std::size_t j = 0; j < i; ++j) {
                if (!work.consume(1))
                    return failure(MovementStatus::workLimit);
                if (hosts_[j]->identity_.value == hosts_[i]->identity_.value)
                    return {ExecutionIssue::invalidInput};
            }
        }
        return {};
    }
    static bool sameReceipt(const std::optional<ExecutionReceipt>& receipt,
                            const MovementCommand& command) {
        return receipt && receipt->execution == command.execution()
               && receipt->sequence == command.sequence();
    }
    static ExecutionProblem failure(MovementStatus status) {
        return {ExecutionIssue::movementFailure, status};
    }
    static ExecutionProblem unsupported() {
        return {ExecutionIssue::movementFailure,
                MovementStatus::unsupported,
                MovementRefusal::capability};
    }
    static bool matches(const ForceHost& host,
                        const MovementCommand& command,
                        double clock,
                        std::optional<ForceGroupStep> step) {
        const auto current = host.snapshot();
        const auto& receipt = host.state_.receipt;
        const bool continuing = host.state_.stop.has_value();
        if (step) {
            if (!host.state_.active || host.state_.active->model() != command.model()
                || host.state_.elapsed != step->begin || !receipt || !receipt->observation
                || receipt->execution != command.execution()
                || receipt->observation->version != current.version)
                return false;
            if (continuing ? command.kind() != MovementCommandKind::interrupt
                                 || !sameReceipt(receipt, command)
                                 || receipt->status != ExecutionReceiptStatus::unknown
                           : receipt->status != ExecutionReceiptStatus::applied)
                return false;
        } else if (continuing || command.before().version <= host.state_.settledBeginVersion)
            return false;
        const auto& before = continuing ? *receipt->observation : command.before();
        return current.source == before.source
               && current.source == command.candidate().sourceRevision()
               && current.version == before.version
               && current.version != std::numeric_limits<std::uint64_t>::max()
               && current.time == clock && current.time == before.time
               && current.owner == before.owner && current.state == before.state
               && command.model()->revision() == command.candidate().modelRevision();
    }
    static ExecutionProblem stage(ForceHost& shadow,
                                  const MovementCommand& command,
                                  std::optional<ForceGroupStep> step,
                                  WorkContext& context) {
        const auto receipt = shadow.submit(command, context);
        if (receipt.problem.issue != ExecutionIssue::none)
            return receipt.problem;
        if (command.kind() != MovementCommandKind::interrupt) {
            if (receipt.status != ExecutionReceiptStatus::applied)
                return {ExecutionIssue::declined};
            if (!step)
                shadow.state_.settledBeginVersion = command.before().version;
            return {};
        }
        if (receipt.status != ExecutionReceiptStatus::unknown || !shadow.state_.stop)
            return {ExecutionIssue::invalidInput};
        const auto duration = command.candidate().request().duration;
        if (shadow.state_.motion.sample(duration).velocity != Vec3{})
            return unsupported();
        shadow.state_.lastPhysicsProblem = {};
        try {
            shadow.continueForStopUntil(step->end, context);
            if (step->end == duration) {
                if (shadow.state_.body.velocity != Vec3{}
                    || (shadow.settings_.constraint == ForceConstraint::support
                        && !shadow.state_.body.support))
                    return {ExecutionIssue::deviation};
                shadow.completeStop();
            } else
                shadow.state_.receipt->observation = shadow.snapshot();
        } catch (const std::bad_alloc&) {
            throw;
        } catch (...) {
            const auto problem = shadow.state_.lastPhysicsProblem;
            return problem.issue == ExecutionIssue::none ? failure(MovementStatus::callbackFailure)
                                                         : problem;
        }
        return {};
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
    std::optional<ForceGroupStep> lastStep_;
};
} // namespace rgn::studio::simulation
