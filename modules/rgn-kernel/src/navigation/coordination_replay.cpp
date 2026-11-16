// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/coordination_replay.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>

namespace rgn {
namespace {
using Status = CoordinationReplayStatus;

Status readStatus(SearchSourceStatus status) noexcept {
    switch (status) {
        case SearchSourceStatus::ready:
            return Status::ready;
        case SearchSourceStatus::stale:
            return Status::stale;
        case SearchSourceStatus::stateLimit:
            return Status::stateLimit;
        case SearchSourceStatus::numericRange:
            return Status::numericRange;
        case SearchSourceStatus::workLimit:
            return Status::workLimit;
        default:
            return Status::invalid;
    }
}
bool sameObservation(const MovementObservation& a, const MovementObservation& b) noexcept {
    return a.body.value == b.body.value && a.source == b.source && a.version == b.version
           && a.time == b.time && a.state == b.state && a.owner == b.owner;
}
bool timeMatches(double observed, double planned, double tolerance) noexcept {
    return std::isfinite(observed) && std::abs(observed - planned) <= tolerance;
}
} // namespace

std::uint64_t MovementExecution::coordinationIdentity() const noexcept {
    if (coordinationIdentity_)
        return coordinationIdentity_;
    // One stamp per participating authority, regardless of slots or ticks.
    // O(1) space and one uncontended CAS; concurrent enrolments may retry.
    // The stamp is local to this process and never crosses the host ABI.
    // Exhaustion refuses enrolment instead of reusing a retired stamp.
    static std::atomic_uint64_t lastIdentity{};
    auto previous = lastIdentity.load(std::memory_order_relaxed);
    do {
        if (previous == std::numeric_limits<std::uint64_t>::max())
            return 0;
    } while (
        !lastIdentity.compare_exchange_weak(previous, previous + 1, std::memory_order_relaxed));
    coordinationIdentity_ = previous + 1;
    return coordinationIdentity_;
}

CoordinationReplay::CoordinationReplay(const CoordinationSchedule& schedule,
                                       const SearchReport& report,
                                       std::span<const SearchPathStep> path,
                                       std::span<const CoordinationReplayRoute> routes,
                                       std::span<CoordinationReplayMember> storage) noexcept
    : schedule_(schedule), report_(report), path_(path), routes_(routes), storage_(storage) {}

Status CoordinationReplay::open(std::span<const CoordinationReplayInput> input,
                                std::span<std::uint64_t> progress,
                                WorkBudget& work) noexcept {
    if (open_ || report_.status != SearchStatus::found || path_.empty()
        || report_.pathSize != path_.size() || !report_.revision.identity
        || !report_.revision.revision)
        return Status::invalid;
    if (schedule_.revision() != report_.revision)
        return Status::stale;
    if (next_ == path_.size() - 1) {
        if (next_ != 0)
            return Status::completed;
        if (!work.consume(schedule_.legCounts().size()))
            return Status::workLimit;
        return path_.front().state == SearchState{} && !path_.front().action
                       && std::ranges::all_of(schedule_.legCounts(),
                                              [](auto count) { return count == 0; })
                   ? Status::completed
                   : Status::invalid;
    }
    const auto legs = schedule_.legCounts();
    if (input.size() != legs.size() || routes_.size() != legs.size())
        return Status::invalid;
    if (storage_.size() < legs.size())
        return Status::stateLimit;
    const auto read = schedule_.readSlot(report_, path_, next_, progress, work);
    if (!read.slot)
        return readStatus(read.status);
    const auto& slot = *read.slot;
    if (!work.consume(legs.size()) || !work.consume(legs.size()))
        return Status::workLimit;
    const auto time = input.front().observation.time;
    if (!timeMatches(time, slot.begin, schedule_.clockTolerance()))
        return Status::refused;

    // For A members, uniqueness checks cost O(A^2) work, O(1) scratch,
    // without a heap index. Charge comparisons before reading each prefix.
    // The caller's O(A) binding storage is updated only on success.
    for (std::size_t member = 0; member < legs.size(); ++member) {
        const auto& entry = input[member];
        const auto& route = routes_[member];
        if (!entry.execution || route.states.size() != legs[member] + 1
            || route.legModels.size() != legs[member]
            || route.holdModels.size() != route.states.size()
            || entry.observation.body.value != route.body.value)
            return Status::invalid;
        const auto model = slot.moves(member) ? route.legModels[slot.progress[member]]
                                              : route.holdModels[slot.progress[member]];
        if (!model.identity || !model.revision)
            return Status::invalid;
        if (entry.observation.owner || entry.observation.time != time
            || entry.observation.state != route.states[slot.progress[member]]
            || entry.execution->report().phase != ExecutionPhase::ready
            || entry.execution->pending())
            return Status::refused;
        if (!work.consume(member))
            return Status::workLimit;
        for (const auto& previous : input.first(member))
            if (previous.execution == entry.execution
                || previous.observation.body.value == entry.observation.body.value)
                return Status::invalid;
        if (!entry.execution->coordinationIdentity())
            return Status::numericRange;
    }
    if (schedule_.revision() != report_.revision)
        return Status::stale;
    for (std::size_t member = 0; member < legs.size(); ++member) {
        const auto& route = routes_[member];
        const auto progressIndex = slot.progress[member];
        const bool moving = slot.moves(member);
        const auto endpoint = progressIndex + (moving ? 1 : 0);
        const auto model =
            moving ? route.legModels[progressIndex] : route.holdModels[progressIndex];
        storage_[member] = {input[member].execution->coordinationIdentity_,
                            input[member].observation,
                            route.states[endpoint],
                            model,
                            false};
    }
    duration_ = slot.end - slot.begin;
    end_ = slot.end;
    open_ = true;
    return Status::ready;
}

Status CoordinationReplay::approve(std::size_t member,
                                   const MovementExecution& execution,
                                   const MovementObservation& fresh,
                                   WorkBudget& work) noexcept {
    if (!open_ || member >= routes_.size())
        return Status::invalid;
    if (schedule_.revision() != report_.revision)
        return Status::stale;
    if (!work.consume(1))
        return Status::workLimit;
    auto& entry = storage_[member];
    if (execution.coordinationIdentity_ != entry.authorityIdentity)
        return Status::stale;
    const auto& pending = execution.pending();
    if (!pending || pending->kind() != MovementCommandKind::begin || !pending->releasesAtPhaseEnd()
        || !sameObservation(fresh, entry.before)
        || !sameObservation(pending->before(), entry.before))
        return Status::refused;
    const auto& request = pending->candidate().request();
    if (pending->candidate().sourceRevision() != fresh.source
        || request.body.value != fresh.body.value || request.initial != entry.before.state
        || request.terminal != entry.terminal || request.duration != duration_
        || pending->candidate().modelRevision() != entry.model || !pending->model()
        || pending->model()->revision() != entry.model)
        return Status::refused;
    if (schedule_.revision() != report_.revision)
        return Status::stale;
    entry.checked = true;
    return Status::ready;
}

Status CoordinationReplay::settle(std::span<const MovementExecution* const> authorities,
                                  WorkBudget& work) noexcept {
    if (!open_ || authorities.size() != routes_.size())
        return Status::invalid;
    if (!work.consume(routes_.size()))
        return Status::workLimit;
    bool pending = false, running = false, refused = false;
    std::optional<double> time;
    for (std::size_t member = 0; member < authorities.size(); ++member) {
        const auto* authority = authorities[member];
        const auto& entry = storage_[member];
        if (!authority || authority->coordinationIdentity_ != entry.authorityIdentity)
            return Status::stale;
        const auto& execution = *authority;
        if (execution.pending()) {
            pending = true;
            continue;
        }
        const auto arrival = execution.arrival();
        if (!arrival) {
            const auto phase = execution.report().phase;
            if (phase == ExecutionPhase::ready || phase == ExecutionPhase::active
                || phase == ExecutionPhase::needsInterruption)
                running = true;
            else
                refused = true;
            continue;
        }
        if (!entry.checked || arrival->body.value != entry.before.body.value
            || arrival->source != entry.before.source || arrival->version <= entry.before.version
            || arrival->owner || arrival->state != entry.terminal
            || !timeMatches(arrival->time, end_, schedule_.clockTolerance())
            || (time && arrival->time != *time))
            refused = true;
        time = arrival->time;
    }
    if (pending)
        return Status::awaitingReceipt;
    if (refused)
        return Status::refused;
    if (running)
        return Status::awaitingBoundary;
    open_ = false;
    ++next_;
    return next_ == path_.size() - 1 ? Status::completed : Status::ready;
}
} // namespace rgn
