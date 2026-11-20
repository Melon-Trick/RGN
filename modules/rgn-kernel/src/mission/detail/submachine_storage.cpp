// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "machine_storage.h"
#include "setup.h"
#include "submachine_storage.h"

namespace rgn::mission_detail {
MountedMachine::MountedMachine(const MissionSubmachine& mount,
                               std::shared_ptr<const MachineStorage> child,
                               std::pmr::memory_resource& memory)
    : owner(mount.owner), completed(mount.completed), limits(mount.limits),
      definition(std::move(child)), inputs(mount.inputs.begin(), mount.inputs.end(), &memory),
      outputs(&memory) {
    outputs.reserve(mount.outputs.size());
    for (const auto& port : mount.outputs)
        outputs.push_back({port});
}

namespace {
bool resolvePorts(const MachineStorage& parent, MountedMachine& mount, WorkBudget& work) noexcept {
    const auto& child = *mount.definition;
    for (const auto& port : mount.inputs) {
        const auto source = findSlot(parent.events, port.parent, work);
        const auto destination = findSlot(child.events, port.child, work);
        if (!source || !destination
            || parent.events[*source].kind != child.events[*destination].kind
            || parent.events[*source].origin != MissionEventOrigin::external
            || child.events[*destination].origin != MissionEventOrigin::external)
            return false;
    }
    for (auto& port : mount.outputs) {
        const auto source = findSlot(child.facts, port.declaration.child, work);
        const auto destination = findSlot(parent.facts, port.declaration.parent, work);
        if (!source || !destination || parent.facts[*destination].kind != child.facts[*source].kind)
            return false;
        port.childSlot = *source;
        port.parentSlot = *destination;
    }
    if (!chargeSort(mount.inputs.size(), work) || !chargeSort(mount.outputs.size(), work))
        return false;
    constexpr auto targetFact = [](const ResolvedOutputPort& port) { return port.parentSlot; };
    std::ranges::sort(mount.inputs, {}, &MissionEventPort::parent);
    std::ranges::sort(mount.outputs, {}, targetFact);
    return std::ranges::adjacent_find(mount.inputs, {}, &MissionEventPort::parent)
               == mount.inputs.end()
           && std::ranges::adjacent_find(mount.outputs, {}, targetFact) == mount.outputs.end();
}
}

DecisionStatus compileSubmachines(MachineStorage& machine, WorkBudget& work) noexcept {
    auto refuse = [&] {
        return work.exhausted() ? DecisionStatus::workLimit : DecisionStatus::invalidInput;
    };
    for (auto& mount : machine.mounts) {
        const auto owner = findSlot(machine.states, mount.owner, work);
        const auto completed = findSlot(machine.events, mount.completed, work);
        if (!owner || !completed || machine.states[*owner].terminal
            || (!machine.hierarchy.empty() && machine.hierarchy[*owner].initialLeaf != *owner)
            || machine.events[*completed].kind != MissionValueKind::unit
            || machine.events[*completed].origin == MissionEventOrigin::action)
            return refuse();
        mount.ownerSlot = *owner;
        machine.events[*completed].origin = MissionEventOrigin::submachine;
        machine.requiresActionOwner |= mount.definition->requiresActionOwner;
        machine.submachineDepth =
            std::max(machine.submachineDepth, mount.definition->submachineDepth + 1);
    }
    for (auto& mount : machine.mounts) {
        if (!resolvePorts(machine, mount, work))
            return refuse();
    }
    if (!chargeSort(machine.mounts.size(), work))
        return DecisionStatus::workLimit;
    std::ranges::sort(machine.mounts, {}, &MountedMachine::ownerSlot);
    if (std::ranges::adjacent_find(machine.mounts, {}, &MountedMachine::ownerSlot)
        != machine.mounts.end())
        return DecisionStatus::invalidInput;
    return DecisionStatus::ready;
}

const MountedMachine*
findMount(const MachineStorage& machine, std::size_t state, WorkBudget& work) noexcept {
    // M mounts: O(log M) lookup and O(1) scratch. Flat states with no mounts
    // need no lookup or credits. Immutable child definitions stay shared.
    const auto& mounts = machine.mounts;
    if (mounts.empty() || !work.consume(std::bit_width(mounts.size()) + 1))
        return nullptr;
    const auto found = std::ranges::lower_bound(mounts, state, {}, &MountedMachine::ownerSlot);
    return found == mounts.end() || found->ownerSlot != state ? nullptr : &*found;
}

std::optional<MissionEventId>
mapInput(const MountedMachine& mount, MissionEventId event, WorkBudget& work) noexcept {
    // P input ports: O(log P) time, O(1) scratch; pass-by-value events let
    // nested missions borrow the same step without adding per-port buffers.
    if (mount.inputs.empty() || !work.consume(std::bit_width(mount.inputs.size()) + 1))
        return {};
    const auto found = std::ranges::lower_bound(mount.inputs, event, {}, &MissionEventPort::parent);
    if (found == mount.inputs.end() || found->parent != event)
        return {};
    return found->child;
}
}
