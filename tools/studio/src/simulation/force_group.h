// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "force_host.h"
#include "force_permit_coordination.h"
#include <rgn/motion/coordination.h>
#include <array>
#include <type_traits>
#include <variant>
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
    struct BrakeRequest {
        std::span<const MovementEngagement> engagements;
        double duration;
    };
    enum class Mode {
        nominal,
        earlyStop,
        mixed,
        timeline
    };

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

    // The caller retains the ordered host list through every receipt. For G
    // hosts, distinct identities take O(G²) charged comparisons and O(1)
    // scratch. Permit checks have their own charged scan. Reserve the O(G)
    // publication before moving any host to the direct group authority.
    MovementStatus bindRegionalSlot(std::span<ForceHost* const> hosts,
                                    ForcePermitCoordination& serial,
                                    WorkBudget& work) noexcept {
        if (!hosts_.empty() || hosts.size() < 2)
            return MovementStatus::invalidInput;
        if (hosts.size() > limits_.maximumMembers)
            return MovementStatus::phaseLimit;
        for (std::size_t i = 0; i < hosts.size(); ++i) {
            if (!work.consume(1))
                return MovementStatus::workLimit;
            const auto* host = hosts[i];
            if (!host || host->group_ || host->coordination_ != &serial
                || !host->coordinatedRegional() || !host->regionalAvailable()
                || !regionalIdle(*host) || !host->regionalRest(host->state_.body))
                return MovementStatus::invalidInput;
            for (const auto* previous : hosts.first(i)) {
                if (!work.consume(1))
                    return MovementStatus::workLimit;
                if (host->identity_.value == previous->identity_.value)
                    return MovementStatus::invalidInput;
            }
        }
        if (const auto status = serial.verifyRegionalDetach(hosts, work);
            status != MovementStatus::ready)
            return status;
        if (!work.consume(hosts.size()))
            return MovementStatus::workLimit;
        regionalCoordination_ = &serial;
        hosts_ = hosts;
        for (auto* host : hosts_) {
            host->group_ = this;
            host->coordination_ = nullptr;
            host->regional_->mode = ForceRegionalSettings::Mode::direct;
        }
        return MovementStatus::ready;
    }

    bool releaseRegionalSlot() noexcept {
        if (!regionalCoordination_)
            return false;
        for (const auto* host : hosts_)
            if (!regionalIdle(*host) || !host->regionalRest(host->state_.body))
                return false;
        for (auto* host : hosts_) {
            host->group_ = nullptr;
            host->coordination_ = regionalCoordination_;
            host->regional_->mode = ForceRegionalSettings::Mode::coordinatedRest;
        }
        regionalCoordination_ = nullptr;
        hosts_ = {};
        lastStep_.reset();
        return true;
    }

    bool regionalSlotBound() const noexcept {
        return regionalCoordination_ != nullptr;
    }

    // During an active phase, a population and an explicit step select a
    // mixed transaction. Each interrupt brakes then holds to the common
    // nominal end. Later steps must keep supplying a current population.
    ExecutionProblem apply(std::span<const ForceGroupCommand> commands,
                           std::span<std::byte> scratch,
                           WorkBudget& work,
                           const AvoidancePopulation* population = nullptr,
                           std::optional<ForceGroupStep> continuation = {},
                           CoordinationProofWork* admissionWork = nullptr) {
        if (admissionWork)
            *admissionWork = {};
        return transact(commands, scratch, work, population, continuation, nullptr, admissionWork);
    }

    // At a junction, a population is required. Each body either enters its
    // new phase or supplies its last applied advance as a receipt witness.
    // Between junctions, every body advances by one common physical duration.
    ExecutionProblem applyTimeline(std::span<const ForceGroupCommand> commands,
                                   std::span<std::byte> scratch,
                                   WorkBudget& work,
                                   const AvoidancePopulation* junction = nullptr) {
        return transact(commands, scratch, work, junction, {}, nullptr, nullptr, true);
    }

    // Select the brake at the current synchronized boundary. The duration
    // includes the hold and must finish strictly before each nominal end.
    ExecutionProblem stopEarly(std::span<const ForceGroupCommand> commands,
                               std::span<const MovementEngagement> engagements,
                               const AvoidancePopulation& population,
                               double duration,
                               std::span<std::byte> scratch,
                               WorkBudget& work) {
        const BrakeRequest brake{engagements, duration};
        return transact(commands, scratch, work, &population, {}, &brake, nullptr);
    }

    // A regional phase can use a different local clock from its peer's
    // longer hold. The host clocks and the physical step must still agree.
    static ExecutionProblem advanceRegionalPair(ForceHost& waiting,
                                                const MovementCommand& hold,
                                                ForceHost& moving,
                                                const MovementCommand& travel,
                                                std::span<std::byte> scratch,
                                                WorkBudget& work) {
        if (!regionalPair(waiting, moving))
            return unsupported();
        const std::array hosts{&waiting, &moving};
        const std::array commands{&hold, &travel};
        const std::array before{waiting.snapshot(), moving.snapshot()};
        if (hold.coordination() || hold.regionalRevision() || !travel.regionalRevision()
            || hold.candidate().request().initial != hold.candidate().request().terminal
            || !waiting.regionalRest(before[0].state) || before[0].time != before[1].time)
            return {ExecutionIssue::invalidInput};

        const auto current = [&](std::size_t i) {
            const auto& host = *hosts[i];
            const auto& command = *commands[i];
            if (!work.consume(1))
                return failure(MovementStatus::workLimit);
            if (!host.regionalAvailable() || host.state_.stop
                || !host.regionalContact(command.candidate().program().contact)
                || command.kind() != MovementCommandKind::advance)
                return unsupported();
            if (!host.state_.active || !host.state_.receipt
                || host.state_.receipt->status != ExecutionReceiptStatus::applied
                || host.state_.receipt->problem.issue != ExecutionIssue::none
                || !force_detail::sameObservation(command.before(), host.snapshot())
                || command.model()->revision() != command.candidate().modelRevision())
                return ExecutionProblem{ExecutionIssue::staleObservation};
            return host.regionalCommandProblem(command);
        };
        std::pmr::monotonic_buffer_resource memory(
            scratch.data(), scratch.size(), std::pmr::null_memory_resource());
        WorkContext context{work, memory};
        try {
            // Two fixed-size host snapshots and completion records. O(1)
            // staging time and space, plus charged trace and permit checks.
            // Neither staging copy writes its shared permit registration.
            std::pmr::vector<ForceHost> staged(&memory);
            staged.reserve(hosts.size());
            std::array<ForceHost::StepPreparation, 2> preparation{};
            auto preparedPeer = before[1];
            for (std::size_t i = 0; i < hosts.size(); ++i) {
                if (const auto problem = current(i); problem.issue != ExecutionIssue::none)
                    return problem;
                auto& shadow = staged.emplace_back(*hosts[i]);
                preparation[i].peer = &preparedPeer;
                const auto receipt = shadow.dispatch(*commands[i], context, &preparation[i]);
                if (receipt.problem.issue != ExecutionIssue::none)
                    return receipt.problem;
                if (receipt.status != ExecutionReceiptStatus::applied || !receipt.observation)
                    return {ExecutionIssue::declined};
                if (i == 0)
                    preparedPeer = *receipt.observation;
            }
            if (preparedPeer.state != before[0].state
                || staged[0].state_.clock != staged[1].state_.clock
                || staged[0].state_.clock <= before[0].time
                || (travel.coordination() && travel.phaseFinal()
                    && (!preparation[1].completion
                        || preparation[1].completion->state
                               != travel.candidate().request().terminal)))
                return {ExecutionIssue::deviation};
            for (std::size_t i = 0; i < hosts.size(); ++i)
                if (const auto problem = current(i); problem.issue != ExecutionIssue::none)
                    return problem;
            for (std::size_t i = 0; i < hosts.size(); ++i)
                publish(*hosts[i], staged[i]);
            for (std::size_t i = 0; i < hosts.size(); ++i)
                if (preparation[i].completion)
                    hosts[i]->coordination_->completed(*commands[i], *preparation[i].completion);
            return {};
        } catch (const std::bad_alloc&) {
            return failure(MovementStatus::memoryLimit);
        } catch (...) {
            return failure(MovementStatus::callbackFailure);
        }
    }

    static constexpr std::size_t regionalPairStagingBytes() noexcept {
        return 2 * sizeof(ForceHost);
    }

    // The host supplies a complete current population with its conservative
    // body envelopes. The committed permit stays live until joint receipt
    // settlement, including when delivery of one applied stop is unknown.
    static ExecutionProblem stopRegionalPair(ForceHost& waiting,
                                             const MovementCommand& hold,
                                             ForceHost& moving,
                                             const MovementCommand& travel,
                                             ForcePermitCoordination& coordination,
                                             const AvoidancePopulation& population,
                                             double duration,
                                             std::span<std::byte> scratch,
                                             WorkBudget& work) {
        if (!regionalPair(waiting, moving) || moving.coordination_ != &coordination
            || hold.coordination() || !travel.coordination())
            return unsupported();
        const std::array hosts{&waiting, &moving};
        const std::array commands{&hold, &travel};
        const std::array before{waiting.snapshot(), moving.snapshot()};
        const auto clock = before.front().time;
        const auto deadline = clock + duration;
        if (!std::isfinite(deadline) || !(duration > 0) || deadline - clock != duration
            || before[0].time != before[1].time)
            return failure(MovementStatus::numericRange);
        const auto current = [&](std::size_t index) {
            if (!work.consume(1))
                return failure(MovementStatus::workLimit);
            const auto& host = *hosts[index];
            const auto& command = *commands[index];
            const auto& state = host.state_;
            if (!host.regionalAvailable() || command.kind() != MovementCommandKind::interrupt
                || duration > host.regional_->maximumBrakeDuration)
                return unsupported();
            if (state.stop || state.brake || !state.active
                || !force_detail::sameObservation(before[index], host.snapshot())
                || !force_detail::sameObservation(command.before(), before[index])
                || before[index].owner != command.execution()
                || command.coordination() != state.active->coordination() || !state.receipt
                || state.receipt->execution != command.execution()
                || state.receipt->sequence != state.lastSequence
                || state.lastSequence == std::numeric_limits<std::uint64_t>::max()
                || command.sequence() != state.lastSequence + 1
                || (state.receipt->status != ExecutionReceiptStatus::declined
                    && state.receipt->status != ExecutionReceiptStatus::applied))
                return ExecutionProblem{ExecutionIssue::staleObservation};
            if (state.version >= std::numeric_limits<std::uint64_t>::max() - 1)
                return failure(MovementStatus::numericRange);
            return ExecutionProblem{};
        };
        std::pmr::monotonic_buffer_resource memory(
            scratch.data(), scratch.size(), std::pmr::null_memory_resource());
        WorkContext context{work, memory};
        try {
            // Two state copies and two analytic trace views, O(1) staging
            // space and work, excluding charged world and separation checks.
            // Both complete traces are applied only to the private copies.
            std::pmr::vector<ForceHost> staged(&memory);
            staged.reserve(hosts.size());
            for (std::size_t i = 0; i < hosts.size(); ++i) {
                if (const auto problem = current(i); problem.issue != ExecutionIssue::none)
                    return problem;
                auto& shadow = staged.emplace_back(*hosts[i]);
                if (const auto problem = prepareMixedBrake(shadow, before[i], duration, context);
                    problem.issue != ExecutionIssue::none)
                    return problem;
            }
            const auto& held = *staged[0].state_.brake;
            const auto& brake = *staged[1].state_.brake;
            ForceStop::Window holdPath(held.motion, held.duration, 0, duration, duration);
            ForceStop::Window brakePath(brake.motion, brake.duration, 0, duration, duration);
            ForcePermitSlot* permit = nullptr;
            if (const auto proof = coordination.verifyRegionalStop(waiting,
                                                                   moving,
                                                                   travel,
                                                                   before[0],
                                                                   before[1],
                                                                   holdPath,
                                                                   brakePath,
                                                                   population,
                                                                   deadline,
                                                                   context,
                                                                   permit);
                proof.issue != ExecutionIssue::none)
                return proof;
            if (const auto stopped =
                    stageStopTrace(staged[0], hold, holdPath, held.force, deadline, true, context);
                stopped.issue != ExecutionIssue::none)
                return stopped;
            if (const auto stopped = stageStopTrace(
                    staged[1], travel, brakePath, brake.force, deadline, true, context);
                stopped.issue != ExecutionIssue::none)
                return stopped;
            if (staged[0].state_.body != before[0].state)
                return {ExecutionIssue::deviation};
            for (std::size_t i = 0; i < hosts.size(); ++i)
                if (const auto problem = current(i); problem.issue != ExecutionIssue::none)
                    return problem;
            for (std::size_t i = 0; i < hosts.size(); ++i)
                publish(*hosts[i], staged[i]);
            permit->stopSequences_ = std::array{hold.sequence(), travel.sequence()};
            return {};
        } catch (const std::bad_alloc&) {
            return failure(MovementStatus::memoryLimit);
        } catch (...) {
            return failure(MovementStatus::callbackFailure);
        }
    }

    // The caller abandons the two uncommitted commands after a refused
    // preparation. Both declines are published without changing physical
    // observations, releasing permits, or needing another geometry query.
    static std::optional<std::array<ExecutionReceipt, 2>>
    declineRegionalPair(ForceHost& waiting,
                        const MovementCommand& hold,
                        ForceHost& moving,
                        const MovementCommand& travel,
                        ExecutionProblem problem,
                        WorkBudget& reserved) {
        if (!regionalPair(waiting, moving) || problem.issue == ExecutionIssue::none
            || !reserved.consume(2))
            return {};
        const std::array hosts{&waiting, &moving};
        const std::array commands{&hold, &travel};
        std::array<ExecutionReceipt, 2> receipts;
        bool repeated = true;
        for (std::size_t i = 0; i < hosts.size(); ++i) {
            const auto& cached = hosts[i]->state_.receipt;
            if (!sameReceipt(cached, *commands[i])
                || cached->status != ExecutionReceiptStatus::declined) {
                repeated = false;
                break;
            }
            receipts[i] = *cached;
        }
        if (repeated)
            return receipts;
        // Two fixed-size receipts, O(1) work and scratch. The ordered
        // sequence is consumed only after validating both hosts; an
        // applied or unknown command cannot be replaced with a decline.
        const auto clock = waiting.state_.clock;
        for (std::size_t i = 0; i < hosts.size(); ++i) {
            const auto& host = *hosts[i];
            const auto& command = *commands[i];
            const auto& state = host.state_;
            const auto observed = host.snapshot();
            if (command.kind() != MovementCommandKind::advance || !state.active || state.stop
                || observed.owner != command.execution()
                || observed.body.value != command.before().body.value || observed.time != clock
                || observed.time != command.before().time
                || observed.version != command.before().version
                || observed.state != command.before().state
                || state.lastSequence == std::numeric_limits<std::uint64_t>::max()
                || command.sequence() != state.lastSequence + 1 || !state.receipt
                || state.receipt->execution != command.execution()
                || state.receipt->sequence != state.lastSequence
                || state.receipt->status != ExecutionReceiptStatus::applied)
                return {};
            receipts[i] = {command.execution(),
                           command.sequence(),
                           ExecutionReceiptStatus::declined,
                           problem,
                           observed};
        }
        for (std::size_t i = 0; i < hosts.size(); ++i) {
            hosts[i]->state_.lastSequence = receipts[i].sequence;
            hosts[i]->state_.receipt = receipts[i];
        }
        return receipts;
    }

private:
    static bool regionalIdle(const ForceHost& host) noexcept {
        const auto& state = host.state_;
        return !state.owner && !state.active && !state.stop && !state.brake && !state.regionalOffer
               && !state.regionalBoundary;
    }

    ExecutionProblem
    checkBrakeWindow(const ForceHost& host, bool regional, double duration) const noexcept {
        const auto& active = host.state_.active;
        const auto window = active ? active->regionalRevision() : std::nullopt;
        if (!regional)
            return window ? unsupported() : ExecutionProblem{};
        if (!host.regionalAvailable() || duration > host.regional_->maximumBrakeDuration)
            return unsupported();
        if (!window) {
            // A bound slot may contain an ordinary stationary phase. Its
            // observed rest, not a regional handoff permit, is the anchor.
            if (!regionalCoordination_ || !active || !active->releasesAtPhaseEnd())
                return unsupported();
            const auto& hold = active->candidate().request();
            if (hold.initial != hold.terminal || hold.initial != host.state_.body
                || !host.regionalRest(hold.initial))
                return unsupported();
            return {};
        }
        return host.regional_->coverage.current(*window) ? ExecutionProblem{}
                                                         : failure(MovementStatus::stale);
    }

    static bool regionalPair(const ForceHost& waiting, const ForceHost& moving) noexcept {
        return &waiting != &moving && waiting.identity_.value != moving.identity_.value
               && waiting.coordination_ && waiting.coordination_ == moving.coordination_
               && waiting.coordinatedRegional() && moving.coordinatedRegional();
    }

    static void publish(ForceHost& host, ForceHost& staged) noexcept {
        host.state_ = std::move(staged.state_);
        host.appliedCommands = staged.appliedCommands;
        host.physicsSteps = staged.physicsSteps;
        host.normalContacts = staged.normalContacts;
    }

    ExecutionProblem transact(std::span<const ForceGroupCommand> commands,
                              std::span<std::byte> scratch,
                              WorkBudget& work,
                              const AvoidancePopulation* population,
                              std::optional<ForceGroupStep> continuation,
                              const BrakeRequest* brake,
                              CoordinationProofWork* admissionWork,
                              bool timeline = false) {
        if (const auto problem = validateMembers(commands, work);
            problem.issue != ExecutionIssue::none)
            return problem;
        const auto* representative = &commands.front().command;
        if (regionalCoordination_ && !brake && !representative->regionalRevision()) {
            // A hold can precede the first mover in host order. O(G)
            // charged lookup and O(1) scratch for the shared phase clock.
            for (const auto& entry : commands) {
                if (!work.consume(1))
                    return failure(MovementStatus::workLimit);
                if (entry.command.regionalRevision()) {
                    representative = &entry.command;
                    break;
                }
            }
            if (!representative->regionalRevision())
                return unsupported();
        }
        const auto& first = *representative;
        const bool starting = first.kind() == MovementCommandKind::begin;
        const auto& active = hosts_.front()->state_.active;
        const bool regional = brake
                                  ? regionalCoordination_
                                        || (active ? active->regionalRevision().has_value()
                                                   : lastMode_ == Mode::earlyStop && lastRegional_)
                                  : first.regionalRevision().has_value();
        const bool entering = timeline
                                  ? population != nullptr
                                  : starting || first.kind() == MovementCommandKind::transition;
        const bool mixed = !timeline && !entering && !brake && population;
        const auto mode = timeline ? Mode::timeline
                          : brake  ? Mode::earlyStop
                          : mixed  ? Mode::mixed
                                   : Mode::nominal;
        if (regional && (continuation || mixed || timeline))
            return unsupported();
        if (timeline && !starting && lastMode_ != Mode::timeline)
            return {ExecutionIssue::invalidInput};
        if (brake ? first.kind() != MovementCommandKind::interrupt
                        || brake->engagements.size() != commands.size()
                  : (!entering && first.kind() != MovementCommandKind::advance
                     && first.kind() != MovementCommandKind::interrupt)
                        || (entering && (!population || continuation)) || (mixed && !continuation)
                        || (first.kind() == MovementCommandKind::interrupt && !continuation))
            return unsupported();
        const auto duration = first.candidate().request().duration;
        const auto step =
            entering
                ? std::nullopt
                : std::optional(
                      timeline ? ForceGroupStep{0, first.end() - first.begin()}
                      : brake  ? ForceGroupStep{first.begin(), first.begin() + brake->duration}
                               : continuation.value_or(ForceGroupStep{first.begin(), first.end()}));
        if (step
            && (!std::isfinite(step->begin) || !std::isfinite(step->end) || step->begin < 0
                || step->end <= step->begin || step->end > duration))
            return {ExecutionIssue::invalidInput};
        if (brake && (step->end >= duration || step->end - step->begin != brake->duration))
            return failure(MovementStatus::invalidInput);
        bool repeated = lastStep_ == step && lastMode_ == mode;
        bool allStopping = true;
        bool changingPhase = false;
        const auto memberStep = [&](const MovementCommand& command) {
            return timeline && step ? std::optional(ForceGroupStep{command.begin(), command.end()})
                                    : step;
        };
        const auto witness = [&](const MovementCommand& command) {
            return timeline && entering && command.kind() == MovementCommandKind::advance;
        };
        for (std::size_t i = 0; i < commands.size(); ++i) {
            if (!work.consume(1))
                return failure(MovementStatus::workLimit);
            const auto& command = commands[i].command;
            const auto kind = command.kind();
            const bool hold =
                regional && regionalCoordination_ && !brake && !command.regionalRevision();
            allStopping = allStopping && kind == MovementCommandKind::interrupt;
            changingPhase |=
                kind == MovementCommandKind::begin || kind == MovementCommandKind::transition;
            bool fits;
            if (timeline) {
                const auto phaseChange =
                    starting ? MovementCommandKind::begin : MovementCommandKind::transition;
                fits = entering ? kind == phaseChange || (!starting && witness(command))
                                : kind == MovementCommandKind::advance
                                      && command.end() - command.begin() == step->end
                                      && command.final() == first.final();
            } else if (brake)
                fits = kind == MovementCommandKind::interrupt && command.begin() == step->begin;
            else
                fits = entering ? kind == (hold ? MovementCommandKind::begin : first.kind())
                                : (kind == MovementCommandKind::advance
                                   && command.begin() == step->begin && command.end() == step->end)
                                      || (kind == MovementCommandKind::interrupt && continuation);
            // Non-regional nominal sequences may retain all grants across a
            // local junction. The existing stop paths still require phases
            // that release at their boundary. O(1) checks per member.
            const bool incompatibleRelease =
                !timeline && !regional
                && (brake || mixed || kind == MovementCommandKind::interrupt
                        ? !command.releasesAtPhaseEnd()
                        : command.releasesAtPhaseEnd() != first.releasesAtPhaseEnd());
            if (!fits || incompatibleRelease
                || (!hold && command.regionalRevision().has_value() != (regional && !brake))
                || (!timeline && command.candidate().request().duration != duration)
                || command.coordination())
                return {ExecutionIssue::invalidInput};
            const auto& request = command.candidate().request();
            const auto& program = command.candidate().program();
            if (program.initialVelocityChange != Vec3{} || program.terminalVelocityChange != Vec3{}
                || program.contact == MovementContact::takeoffAndLanding)
                return unsupported();
            if (regional
                && (!hosts_[i]->regionalAvailable() || !hosts_[i]->regionalRest(request.initial)
                    || !hosts_[i]->regionalRest(request.terminal)
                    || !hosts_[i]->regionalContact(program.contact)
                    || command.phaseFinal() != first.phaseFinal()
                    || (hold ? request.initial != request.terminal || !command.releasesAtPhaseEnd()
                                   || command.regionalContinuation().has_value()
                             : command.final() != first.final()
                                   || command.regionalContinuation().has_value()
                                          != first.regionalContinuation().has_value())))
                return unsupported();
            const auto& receipt = hosts_[i]->state_.receipt;
            repeated = repeated && sameReceipt(receipt, command)
                       && receipt->problem.issue == ExecutionIssue::none
                       && (!timeline
                           || (receipt->observation
                               && force_detail::sameObservation(*receipt->observation,
                                                                hosts_[i]->snapshot())))
                       && (receipt->status == ExecutionReceiptStatus::applied
                           || (!brake && kind == MovementCommandKind::interrupt
                               && receipt->status == ExecutionReceiptStatus::unknown));
        }
        if (timeline && entering && !changingPhase)
            return {ExecutionIssue::invalidInput};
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
            // Mixed braking may start from a newer observation than its
            // command. Retain G observed versions in O(G) scratch and time
            // to bind publication to the checked snapshot. Sweep and callback
            // costs are charged separately under the transaction grant.
            std::pmr::vector<std::uint64_t> checkedVersions(&memory);
            if (mixed)
                checkedVersions.reserve(hosts_.size());
            const auto clock = hosts_.front()->state_.clock;
            if (timeline && step) {
                const auto deadline = clock + step->end;
                if (!std::isfinite(deadline) || deadline - clock != step->end)
                    return failure(MovementStatus::numericRange);
            }
            for (std::size_t i = 0; i < hosts_.size(); ++i) {
                if (!work.consume(1))
                    return failure(MovementStatus::workLimit);
                const auto& command = commands[i].command;
                const auto& host = *hosts_[i];
                if (!matches(host, command, clock, memberStep(command), mixed, witness(command)))
                    return {ExecutionIssue::staleObservation};
                if (brake) {
                    const auto problem = checkBrakeWindow(host, regional, brake->duration);
                    if (problem.issue != ExecutionIssue::none)
                        return problem;
                }
                if (mixed)
                    checkedVersions.push_back(host.state_.version);
                auto& shadow = staged.emplace_back(host);
                shadow.group_ = nullptr;
                if (!mixed && host.state_.brake
                    && !(regional && command.kind() == MovementCommandKind::transition))
                    return unsupported();
                if ((mode == Mode::nominal || timeline) && !witness(command)) {
                    const auto prepared = stage(shadow, command, memberStep(command), context);
                    if (prepared.issue != ExecutionIssue::none)
                        return prepared;
                    if (regional && !entering
                        && (command.phaseFinal() || !command.regionalRevision())
                        && shadow.state_.body != command.candidate().request().terminal)
                        return {ExecutionIssue::deviation};
                    if (shadow.state_.clock != staged.front().state_.clock
                        || (timeline && step && shadow.state_.clock != clock + step->end))
                        return {ExecutionIssue::invalidInput};
                } else if (brake && host.state_.stop) {
                    return unsupported();
                }
            }
            if (entering) {
                const auto checked =
                    timeline ? verifyTimelineStart(commands, staged, *population, context)
                             : verifyStart(commands, staged, *population, context, admissionWork);
                if (checked.issue != ExecutionIssue::none)
                    return checked;
            }
            if (brake) {
                const auto checked = stageBraking(commands, staged, *population, *brake, context);
                if (checked.issue != ExecutionIssue::none)
                    return checked;
            }
            if (mixed) {
                const auto checked = stageMixed(
                    commands, staged, *population, *step, duration, allStopping, context);
                if (checked.issue != ExecutionIssue::none)
                    return checked;
            }
            for (std::size_t i = 0; i < hosts_.size(); ++i) {
                if (!work.consume(1))
                    return failure(MovementStatus::workLimit);
                if ((mixed && hosts_[i]->state_.version != checkedVersions[i])
                    || !matches(*hosts_[i],
                                commands[i].command,
                                clock,
                                memberStep(commands[i].command),
                                mixed,
                                witness(commands[i].command)))
                    return {ExecutionIssue::staleObservation};
                if (brake || regional) {
                    const auto problem =
                        brake ? checkBrakeWindow(*hosts_[i], regional, brake->duration)
                              : hosts_[i]->regionalCommandProblem(commands[i].command);
                    if (problem.issue != ExecutionIssue::none)
                        return problem;
                }
            }
            for (std::size_t i = 0; i < hosts_.size(); ++i)
                publish(*hosts_[i], staged[i]);
            lastStep_ = step;
            lastMode_ = mode;
            lastRegional_ = regional;
            return {};
        } catch (const std::bad_alloc&) {
            return failure(MovementStatus::memoryLimit);
        } catch (...) {
            return failure(MovementStatus::callbackFailure);
        }
    }

public:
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
                        std::optional<ForceGroupStep> step,
                        bool mixed,
                        bool witness = false) {
        const auto current = host.snapshot();
        const auto& receipt = host.state_.receipt;
        const bool continuing = host.state_.stop.has_value();
        if (witness)
            return !continuing && host.state_.active && host.state_.owner == command.execution()
                   && current.time == clock && host.state_.elapsed == command.end()
                   && sameReceipt(receipt, command)
                   && receipt->status == ExecutionReceiptStatus::applied
                   && receipt->problem.issue == ExecutionIssue::none && receipt->observation
                   && force_detail::sameObservation(*receipt->observation, current);
        const bool brakeFromCurrent =
            mixed && !continuing && command.kind() == MovementCommandKind::interrupt;
        if (step) {
            if (!host.state_.active || host.state_.active->model() != command.model()
                || host.state_.elapsed != step->begin || !receipt || !receipt->observation
                || receipt->execution != command.execution()
                || (!brakeFromCurrent && receipt->observation->version != current.version))
                return false;
            if (continuing ? command.kind() != MovementCommandKind::interrupt
                                 || !sameReceipt(receipt, command)
                                 || receipt->status != ExecutionReceiptStatus::unknown
                           : receipt->status != ExecutionReceiptStatus::applied)
                return false;
        } else if (continuing || command.before().version <= host.state_.settledBeginVersion)
            return false;
        const auto& before = continuing ? *receipt->observation : command.before();
        const bool observationMatches =
            brakeFromCurrent ? current.version >= before.version
                                   && force_detail::sameObservation(*receipt->observation, before)
                             : current.version == before.version && current.state == before.state;
        return observationMatches && current.source == before.source
               && current.source == command.candidate().sourceRevision()
               && current.version != std::numeric_limits<std::uint64_t>::max()
               && current.time == clock && current.time == before.time
               && current.owner == before.owner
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
                                 WorkContext& context,
                                 CoordinationProofWork* admissionWork) const {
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
            const auto& request = candidate.request();
            if (entry.command.regionalRevision() || regionalCoordination_) {
                // One analytic endpoint per body, O(1) scratch. The whole
                // swept proof and contact query costs are separate.
                const auto end = host.state_.motion.sample(request.duration);
                const MovementState terminal{end.position,
                                             end.velocity,
                                             host.support(end.position, end.velocity),
                                             end.hostState};
                if (host.state_.body != request.initial || terminal != request.terminal)
                    return {ExecutionIssue::deviation};
            }
            auto& path = paths.emplace_back(host.state_.motion, 0, request.duration);
            if (!host.checkTrace(path, &candidate, context))
                return host.state_.lastPhysicsProblem;
            phases.push_back({entry.neighborIndex,
                              entry.command.before(),
                              candidate,
                              path,
                              entry.trackingError});
        }
        const auto checked =
            admissionWork
                ? verifyCoordinatedPhases(population, phases, limits_, context, *admissionWork)
                : verifyCoordinatedPhases(population, phases, limits_, context);
        if (checked.status == MovementStatus::ready)
            return {};
        return {ExecutionIssue::movementFailure, checked.status, checked.refusal};
    }

    ExecutionProblem verifyTimelineStart(std::span<const ForceGroupCommand> commands,
                                         std::span<ForceHost> staged,
                                         const AvoidancePopulation& population,
                                         WorkContext& context) const {
        // Two O(G) passes and O(G) views for G bodies. The swept proof and
        // static world checks use their own charged work. No phase is copied
        // or split, and this proof ends at the earliest next junction.
        auto duration = std::numeric_limits<double>::infinity();
        for (const auto& host : staged) {
            if (!context.work.consume(1))
                return failure(MovementStatus::workLimit);
            if (!host.state_.active || host.state_.yaw || host.playerInput_)
                return unsupported();
            const auto remaining =
                host.state_.active->candidate().request().duration - host.state_.elapsed;
            if (!(remaining > 0))
                return {ExecutionIssue::invalidInput};
            duration = std::min(duration, remaining);
        }
        const auto clock = staged.front().state_.clock;
        const auto deadline = clock + duration;
        if (!std::isfinite(deadline) || deadline - clock != duration)
            return failure(MovementStatus::numericRange);
        std::pmr::vector<ForceTrajectory> paths(&context.memory);
        std::pmr::vector<CoordinatedTrace> traces(&context.memory);
        paths.reserve(staged.size());
        traces.reserve(staged.size());
        for (std::size_t i = 0; i < staged.size(); ++i) {
            if (!context.work.consume(1))
                return failure(MovementStatus::workLimit);
            auto& host = staged[i];
            const auto& entry = commands[i];
            const auto begin = host.state_.elapsed;
            const auto end = begin + duration;
            if (end - begin != duration || end > host.state_.active->candidate().request().duration)
                return failure(MovementStatus::numericRange);
            if (entry.command.kind() != MovementCommandKind::advance) {
                const auto& candidate = entry.command.candidate();
                ForceTrajectory whole(host.state_.motion, 0, candidate.request().duration);
                if (!host.checkTrace(whole, &candidate, context))
                    return host.state_.lastPhysicsProblem;
            }
            auto& path = paths.emplace_back(host.state_.motion, begin, end);
            traces.push_back(
                {entry.neighborIndex, hosts_[i]->snapshot(), path, entry.trackingError});
        }
        const auto checked = verifyCoordinatedTraces(population, traces, limits_, context);
        return checked.status == MovementStatus::ready
                   ? ExecutionProblem{}
                   : ExecutionProblem{
                         ExecutionIssue::movementFailure, checked.status, checked.refusal};
    }

    static ExecutionProblem stageStopTrace(ForceHost& host,
                                           const MovementCommand& command,
                                           ForceStop::Window& path,
                                           Vec3 force,
                                           double deadline,
                                           bool final,
                                           WorkContext& context) {
        const auto receipt = host.submit(command, context);
        if (receipt.problem.issue != ExecutionIssue::none)
            return receipt.problem;
        if (receipt.status != ExecutionReceiptStatus::unknown || !host.state_.stop)
            return {ExecutionIssue::invalidInput};
        const auto sample = path.sample(path.duration());
        if (!host.applyTrace(path, sample.sample, nullptr, context, nullptr))
            return host.state_.lastPhysicsProblem;
        if (host.state_.clock != deadline
            || (host.settings_.constraint == ForceConstraint::support && !host.state_.body.support)
            || (final && host.state_.body.velocity != Vec3{}))
            return {ExecutionIssue::deviation};
        if (path.last < path.rest)
            host.state_.appliedForce = force;
        else if (!host.usesAirControl(host.state_.body))
            host.state_.appliedForce = {};
        if (final)
            host.completeStop();
        else
            host.state_.receipt->observation = host.snapshot();
        return {};
    }

    ExecutionProblem stageBraking(std::span<const ForceGroupCommand> commands,
                                  std::span<ForceHost> staged,
                                  const AvoidancePopulation& population,
                                  const BrakeRequest& request,
                                  WorkContext& context) const {
        // G immutable branches and borrowed windows, O(G) retained for this
        // transaction, no per-tick samples. Swept checks and host callbacks
        // have separate work, all charged under the same grant.
        std::pmr::vector<ForceStop> branches(&context.memory);
        std::pmr::vector<ForceStop::Window> paths(&context.memory);
        std::pmr::vector<CoordinatedContinuation> continuations(&context.memory);
        branches.reserve(staged.size());
        paths.reserve(staged.size());
        continuations.reserve(staged.size());
        const auto clock = staged.front().state_.clock;
        const auto deadline = clock + request.duration;
        if (!std::isfinite(deadline) || deadline - clock != request.duration)
            return failure(MovementStatus::numericRange);
        for (std::size_t i = 0; i < staged.size(); ++i) {
            auto& host = staged[i];
            const auto& entry = commands[i];
            const auto& engagement = request.engagements[i];
            const auto& anchor = engagement.observation();
            if (anchor.body.value != host.identity_.value || anchor.source != host.scene_.revision()
                || anchor.time != clock || anchor.version != host.state_.version
                || anchor.owner != host.state_.owner || anchor.state != host.state_.body
                || engagement.receiptSequence() != host.state_.lastSequence)
                return {ExecutionIssue::staleObservation};
            if (request.duration >= engagement.remaining())
                return unsupported();
            if (anchor.version >= std::numeric_limits<std::uint64_t>::max() - 1)
                return failure(MovementStatus::numericRange);
            host.state_.lastPhysicsProblem = {};
            try {
                auto branch = host.prepareStop(
                    engagement, entry.command.execution(), 0, request.duration, context);
                if (context.work.exhausted())
                    return failure(MovementStatus::workLimit);
                if (!branch)
                    return host.state_.lastPhysicsProblem.issue != ExecutionIssue::none
                               ? host.state_.lastPhysicsProblem
                               : unsupported();
                if (regionalCoordination_ && !host.state_.active->regionalRevision()
                    && (branch->duration_ != 0 || branch->start_ != anchor.state))
                    return {ExecutionIssue::deviation};
                auto& retained = branches.emplace_back(std::move(*branch));
                auto& path = paths.emplace_back(retained, 0, request.duration, request.duration);
                continuations.push_back(
                    {entry.neighborIndex, engagement, path, entry.trackingError});
            } catch (const std::bad_alloc&) {
                throw;
            } catch (...) {
                if (context.work.exhausted())
                    return failure(MovementStatus::workLimit);
                return host.state_.lastPhysicsProblem.issue != ExecutionIssue::none
                           ? host.state_.lastPhysicsProblem
                           : failure(MovementStatus::callbackFailure);
            }
        }
        const auto checked =
            verifyCoordinatedContinuations(population, continuations, limits_, context);
        if (checked.status != MovementStatus::ready)
            return {ExecutionIssue::movementFailure, checked.status, checked.refusal};
        for (std::size_t i = 0; i < staged.size(); ++i) {
            const bool hold = regionalCoordination_ && !staged[i].state_.active->regionalRevision();
            const auto result = stageStopTrace(staged[i],
                                               commands[i].command,
                                               paths[i],
                                               branches[i].force_,
                                               deadline,
                                               true,
                                               context);
            if (result.issue != ExecutionIssue::none)
                return result;
            if (hold && staged[i].state_.body != request.engagements[i].observation().state)
                return {ExecutionIssue::deviation};
        }
        return {};
    }

    struct StopInterval {
        double increment, remaining, next;
    };

    static std::optional<StopInterval>
    stopInterval(double clock, ForceGroupStep step, double duration, bool allStopping) {
        const auto increment = step.end - step.begin;
        const auto remaining = duration - step.begin;
        if (!allStopping) {
            const auto next = clock + increment;
            const auto deadline = clock + remaining;
            if (!std::isfinite(deadline) || next - clock != increment
                || deadline - clock != remaining)
                return {};
            return StopInterval{increment, remaining, next};
        }
        // O(1) directed binary64 arithmetic and scratch. Round the nominal
        // limits down onto the observed clock and recover the exact applied
        // difference. No proof or force integration uses the nominal delta
        // if the two clocks round it differently.
        using body_detail::sumBounds;
        const auto maximumStep = sumBounds(step.end, -step.begin).lo;
        const auto maximumRemaining = sumBounds(duration, -step.begin).lo;
        const auto next = sumBounds(clock, maximumStep).lo;
        const auto deadline = sumBounds(clock, maximumRemaining).lo;
        const auto applied = sumBounds(next, -clock);
        const auto coverage = sumBounds(deadline, -clock).lo;
        if (!std::isfinite(coverage) || !(applied.lo > 0) || applied.lo != applied.hi
            || applied.lo > maximumStep || coverage < applied.lo)
            return {};
        return StopInterval{applied.lo, coverage, next};
    }

    ExecutionProblem stageMixed(std::span<const ForceGroupCommand> commands,
                                std::span<ForceHost> staged,
                                const AvoidancePopulation& population,
                                ForceGroupStep step,
                                double duration,
                                bool allStopping,
                                WorkContext& context) const {
        const auto clock = staged.front().state_.clock;
        const auto interval = stopInterval(clock, step, duration, allStopping);
        if (!interval)
            return failure(MovementStatus::numericRange);
        const auto [increment, remaining, next] = *interval;
        const bool final = step.end == duration;
        // One suffix view per member, O(G) scratch excluding the shared sweep
        // and callbacks. Brake coefficients are retained in the existing host
        // state, O(1) per body; no sample lists or separate protection table.
        using Path = std::variant<ForceTrajectory, ForceStop::Window>;
        std::pmr::vector<Path> paths(&context.memory);
        std::pmr::vector<CoordinatedTrace> traces(&context.memory);
        paths.reserve(staged.size());
        traces.reserve(staged.size());
        for (std::size_t i = 0; i < staged.size(); ++i) {
            if (!context.work.consume(1))
                return failure(MovementStatus::workLimit);
            auto& host = staged[i];
            const auto& entry = commands[i];
            const auto observed = host.snapshot();
            if (entry.command.kind() == MovementCommandKind::interrupt) {
                if (final && observed.version >= std::numeric_limits<std::uint64_t>::max() - 1)
                    return failure(MovementStatus::numericRange);
                const auto prepared =
                    prepareMixedBrake(host, observed, remaining, context, allStopping);
                if (prepared.issue != ExecutionIssue::none)
                    return prepared;
                const auto& brake = *host.state_.brake;
                const auto end = brake.elapsed + remaining;
                if (!std::isfinite(end) || (!allStopping && end - brake.elapsed != remaining))
                    return failure(MovementStatus::numericRange);
                paths.emplace_back(std::in_place_type<ForceStop::Window>,
                                   brake.motion,
                                   brake.duration,
                                   brake.elapsed,
                                   end,
                                   remaining);
            } else {
                paths.emplace_back(
                    std::in_place_type<ForceTrajectory>, host.state_.motion, step.begin, duration);
            }
            auto& path =
                std::visit([](auto& view) -> MovementTrajectory& { return view; }, paths.back());
            traces.push_back({entry.neighborIndex, observed, path, entry.trackingError});
        }
        const auto checked = verifyCoordinatedTraces(population, traces, limits_, context);
        if (checked.status != MovementStatus::ready)
            return {ExecutionIssue::movementFailure, checked.status, checked.refusal};
        for (std::size_t i = 0; i < staged.size(); ++i) {
            if (!context.work.consume(1))
                return failure(MovementStatus::workLimit);
            auto& host = staged[i];
            const auto& command = commands[i].command;
            if (command.kind() == MovementCommandKind::advance) {
                const auto applied = stage(host, command, step, context);
                if (applied.issue != ExecutionIssue::none)
                    return applied;
                if (host.state_.clock != next)
                    return {ExecutionIssue::deviation};
                continue;
            }
            const auto& brake = *host.state_.brake;
            const auto end = brake.elapsed + increment;
            const auto bounds = allStopping ? body_detail::sumBounds(brake.elapsed, increment)
                                            : interval_detail::Interval{end, end};
            if (!std::isfinite(end) || bounds.lo != bounds.hi || end - brake.elapsed != increment)
                return failure(MovementStatus::numericRange);
            ForceStop::Window path(brake.motion, brake.duration, brake.elapsed, end, increment);
            const auto applied =
                stageStopTrace(host, command, path, brake.force, next, final, context);
            if (applied.issue != ExecutionIssue::none)
                return applied;
            host.state_.elapsed = step.end;
            if (host.state_.brake) {
                host.state_.brake->elapsed = end;
                host.state_.brake->version = host.state_.version;
            }
        }
        return {};
    }

    static ExecutionProblem prepareMixedBrake(ForceHost& host,
                                              const MovementObservation& observed,
                                              double remaining,
                                              WorkContext& context,
                                              bool conservative = false) {
        if (const auto& brake = host.state_.brake) {
            if (brake->source != observed.source || brake->version != observed.version)
                return {ExecutionIssue::staleObservation};
            const auto end = conservative ? body_detail::sumBounds(brake->elapsed, remaining).lo
                                          : brake->elapsed + remaining;
            if (brake->duration > end)
                return unsupported();
            return {};
        }
        host.state_.lastPhysicsProblem = {};
        try {
            host.state_.brake =
                host.prepareHeldBrake(observed.state, observed.time, remaining, context);
        } catch (const std::bad_alloc&) {
            throw;
        } catch (...) {
            if (host.state_.lastPhysicsProblem.issue != ExecutionIssue::none)
                return host.state_.lastPhysicsProblem;
            return failure(context.work.exhausted() ? MovementStatus::workLimit
                                                    : MovementStatus::callbackFailure);
        }
        if (context.work.exhausted())
            return failure(MovementStatus::workLimit);
        if (!host.state_.brake)
            return host.state_.lastPhysicsProblem.issue != ExecutionIssue::none
                       ? host.state_.lastPhysicsProblem
                       : unsupported();
        return {};
    }

    const CoordinationLimits limits_;
    std::span<ForceHost* const> hosts_;
    ForceCoordination* regionalCoordination_{};
    std::optional<ForceGroupStep> lastStep_;
    Mode lastMode_{Mode::nominal};
    bool lastRegional_{};
};
} // namespace rgn::studio::simulation
