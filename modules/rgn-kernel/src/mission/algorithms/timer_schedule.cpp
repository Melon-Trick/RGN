// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/instance_storage.h"

namespace rgn::mission_detail {
namespace {
bool scheduleChanges(std::optional<StateChange> change, std::size_t fired) noexcept {
    // Destinations are leaves. A common ancestor equal to the destination
    // therefore denotes the same path and keeps every active deadline.
    return fired != noState || (change && change->destination != change->commonAncestor);
}

bool retained(const InstanceStorage& instance,
              std::size_t index,
              std::optional<StateChange> change,
              std::size_t fired) noexcept {
    if (index == fired)
        return false;
    if (!change)
        return true;
    if (change->commonAncestor == noState)
        return false;
    const auto& machine = *instance.machine;
    const auto owner = machine.timers[instance.timers[index].definition].ownerSlot;
    return machine.depth(owner) <= machine.depth(change->commonAncestor);
}

template <class Visit>
DecisionStatus visitEntered(const MachineStorage& machine,
                            std::optional<StateChange> change,
                            WorkBudget* preparation,
                            Visit visit) noexcept {
    if (!change)
        return DecisionStatus::ready;
    const auto& timers = machine.timers;
    for (auto state = change->destination; state != change->commonAncestor;
         state = machine.parent(state)) {
        // Charge the logarithmic lookup for both prepare and commit.
        if (preparation && !preparation->consume(4 * std::bit_width(timers.size()) + 2))
            return DecisionStatus::workLimit;
        const auto range = std::ranges::equal_range(timers, state, {}, &TimerEntry::ownerSlot);
        for (auto timer = range.begin(); timer != range.end(); ++timer) {
            const auto result = visit(*timer, static_cast<std::size_t>(timer - timers.begin()));
            if (result != DecisionStatus::ready)
                return result;
        }
    }
    return DecisionStatus::ready;
}
}

DecisionStatus prepareTimers(const InstanceStorage& instance,
                             std::optional<StateChange> change,
                             std::size_t fired,
                             MissionTime now,
                             WorkBudget& work) noexcept {
    if (instance.machine->timers.empty() || !scheduleChanges(change, fired))
        return DecisionStatus::ready;
    // A active deadlines, H entered states and M declarations:
    // O(A + H log M + entered timers) per schedule change. The compact
    // preallocated vector avoids an index per inactive timer and an idle
    // scan: the next due timer is cached after each successful change.
    std::size_t count{};
    for (std::size_t index = 0; index < instance.timers.size(); ++index) {
        if (!work.consume(3))
            return DecisionStatus::workLimit;
        if (retained(instance, index, change, fired))
            ++count;
    }
    return visitEntered(*instance.machine, change, &work, [&](const TimerEntry& timer, auto) {
        if (!work.consume(3))
            return DecisionStatus::workLimit;
        if (count == instance.maximumActiveTimers)
            return DecisionStatus::nodeLimit;
        if (now > MissionTime::max() - timer.delay)
            return DecisionStatus::invalidInput;
        ++count;
        return DecisionStatus::ready;
    });
}

void commitTimers(InstanceStorage& instance,
                  std::optional<StateChange> change,
                  std::size_t fired,
                  MissionTime now) noexcept {
    if (instance.machine->timers.empty() || !scheduleChanges(change, fired))
        return;
    auto& timers = instance.timers;
    std::size_t kept{};
    for (std::size_t index = 0; index < timers.size(); ++index) {
        if (retained(instance, index, change, fired))
            timers[kept++] = timers[index];
    }
    timers.resize(kept);
    static_cast<void>(
        visitEntered(*instance.machine, change, nullptr, [&](const auto& timer, auto index) {
            timers.push_back({now + timer.delay, index});
            return DecisionStatus::ready;
        }));
    const auto& declarations = instance.machine->timers;
    auto next = noState;
    for (std::size_t index = 0; index < timers.size(); ++index) {
        if (next == noState
            || std::pair{timers[index].deadline, declarations[timers[index].definition].ordinal}
                   < std::pair{timers[next].deadline,
                               declarations[timers[next].definition].ordinal})
            next = index;
    }
    instance.nextTimer = next;
}
}
