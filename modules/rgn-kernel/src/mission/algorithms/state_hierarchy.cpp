// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/instance_storage.h"

namespace rgn::mission_detail {
namespace {
DecisionStatus linkDeclarations(MachineStorage& machine, WorkBudget& work) {
    if (!work.consume(machine.states.size()))
        return DecisionStatus::workLimit;
    machine.hierarchy.resize(machine.states.size());
    for (const auto& declaration : machine.hierarchyDeclarations) {
        const auto slot = findSlot(machine.states, declaration.id, work);
        if (!slot)
            return DecisionStatus::workLimit;
        auto& entry = machine.hierarchy[*slot];
        if (declaration.parent) {
            const auto parent = findSlot(machine.states, *declaration.parent, work);
            if (!parent || machine.states[*parent].terminal)
                return work.exhausted() ? DecisionStatus::workLimit : DecisionStatus::invalidInput;
            entry.parent = *parent;
        }
        if (declaration.initial) {
            const auto child = findSlot(machine.states, *declaration.initial, work);
            if (!child)
                return work.exhausted() ? DecisionStatus::workLimit : DecisionStatus::invalidInput;
            entry.initialLeaf = *child;
            entry.history = declaration.history;
            if (entry.history != MissionHistory::none)
                entry.historySlot = machine.historySlots++;
        }
    }
    // Before path compilation, initialLeaf holds the directly declared child.
    const auto& states = machine.hierarchy;
    for (std::size_t index = 0; index < states.size(); ++index) {
        if (!work.consume(1))
            return DecisionStatus::workLimit;
        const auto& entry = states[index];
        if ((entry.parent != noState && states[entry.parent].initialLeaf == noState)
            || (entry.initialLeaf != noState && states[entry.initialLeaf].parent != index))
            return DecisionStatus::invalidInput;
    }
    if (states[machine.initial].parent != noState)
        return DecisionStatus::invalidInput;
    return DecisionStatus::ready;
}

DecisionStatus compilePaths(MachineStorage& machine, std::size_t maximumNesting, WorkBudget& work) {
    auto& states = machine.hierarchy;
    const auto pending = noState - 1;
    auto* memory = states.get_allocator().resource();
    std::pmr::vector<std::size_t> path(memory), parentFirst(memory);
    if (!work.consume(states.size()))
        return DecisionStatus::workLimit;
    parentFirst.reserve(states.size());
    // S states: visit each parent link at most once during compilation.
    // O(S) passes and O(S) order plus O(depth) path scratch under setup quota.
    // No recursion and no fresh ancestor walk for an already resolved node.
    for (std::size_t index = 0; index < states.size(); ++index) {
        if (!work.consume(1))
            return DecisionStatus::workLimit;
        auto state = index;
        while (state != noState && states[state].depth == noState) {
            if (!work.consume(1))
                return DecisionStatus::workLimit;
            states[state].depth = pending;
            path.push_back(state);
            state = states[state].parent;
        }
        if (state != noState && states[state].depth == pending)
            return DecisionStatus::invalidInput;
        auto depth = state == noState ? 0 : states[state].depth + 1;
        while (!path.empty()) {
            if (!work.consume(1))
                return DecisionStatus::workLimit;
            if (depth > maximumNesting)
                return DecisionStatus::depthLimit;
            states[path.back()].depth = depth++;
            parentFirst.push_back(path.back());
            path.pop_back();
        }
    }
    if (!work.consume(parentFirst.size()))
        return DecisionStatus::workLimit;
    for (auto position = parentFirst.rbegin(); position != parentFirst.rend(); ++position) {
        auto& entry = states[*position];
        entry.initialLeaf =
            entry.initialLeaf == noState ? *position : states[entry.initialLeaf].initialLeaf;
    }
    machine.initial = states[machine.initial].initialLeaf;
    return DecisionStatus::ready;
}

std::size_t destinationOf(const InstanceStorage& instance,
                          const TransitionEntry& transition) noexcept {
    const auto target = transition.destination;
    const auto& states = instance.machine->hierarchy;
    if (states.empty())
        return target;
    const auto& entry = states[target];
    if (transition.transition.entry != MissionEntry::history)
        return entry.initialLeaf;
    const auto remembered = instance.history[entry.historySlot];
    if (remembered == noState)
        return entry.initialLeaf;
    return entry.history == MissionHistory::deep ? remembered : states[remembered].initialLeaf;
}
}

DecisionStatus
compileHierarchy(MachineStorage& machine, std::size_t maximumNesting, WorkBudget& work) {
    if (machine.hierarchyDeclarations.empty())
        return DecisionStatus::ready;
    const auto status = linkDeclarations(machine, work);
    if (status != DecisionStatus::ready)
        return status;
    const auto compiled = compilePaths(machine, maximumNesting, work);
    std::pmr::vector<HierarchyDeclaration> released(machine.hierarchyDeclarations.get_allocator());
    released.swap(machine.hierarchyDeclarations);
    return compiled;
}

std::optional<StateChange> prepareStateChange(const InstanceStorage& instance,
                                              const TransitionEntry& transition,
                                              WorkBudget& work) noexcept {
    const auto destination = destinationOf(instance, transition);
    const auto& states = instance.machine->hierarchy;
    if (states.empty())
        return StateChange{destination, destination == instance.active ? destination : noState};
    auto source = instance.active;
    auto target = destination;
    // H links on the source and target paths: O(H) time and O(1) scratch.
    // Each credit for alignment also pays for the corresponding exit visit.
    while (source != target && source != noState && target != noState) {
        const bool ascendSource = states[source].depth >= states[target].depth;
        const bool ascendTarget = states[target].depth >= states[source].depth;
        if (!work.consume((ascendSource ? 2 : 0) + (ascendTarget ? 1 : 0)))
            return {};
        if (ascendSource)
            source = states[source].parent;
        if (ascendTarget)
            target = states[target].parent;
    }
    // Equal-depth roots both ascend to the virtual ancestor, so divergence at
    // the root arrives here with both indices equal to noState.
    return StateChange{destination, source};
}

void commitStateChange(InstanceStorage& instance, StateChange change) noexcept {
    const auto& states = instance.machine->hierarchy;
    if (!states.empty()) {
        auto directChild = noState;
        for (auto state = instance.active; state != change.commonAncestor;
             state = states[state].parent) {
            const auto& exited = states[state];
            if (exited.historySlot != noState)
                instance.history[exited.historySlot] =
                    exited.history == MissionHistory::deep ? instance.active : directChild;
            directChild = state;
        }
    }
    instance.active = change.destination;
}
}
