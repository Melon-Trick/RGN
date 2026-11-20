// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/instance_storage.h"
#include "detail/setup.h"

namespace rgn::mission_detail {
InstanceStorage& frameAt(InstanceStorage& root, std::size_t depth) noexcept {
    return depth == 0 ? root : *root.submachines->active[depth - 1].instance;
}

bool terminalLeaf(const MachineStorage& machine, std::size_t leaf) noexcept {
    return machine.states[leaf].terminal && machine.parent(leaf) == noState;
}

std::optional<MissionTime> nextDeadline(const InstanceStorage& instance) noexcept {
    if (instance.nextTimer == noState)
        return {};
    return instance.timers[instance.nextTimer].deadline;
}

DecisionStatus
openSubmachines(InstanceStorage& root, std::size_t maximumDepth, WorkContext& context) noexcept {
    if (root.machine->mounts.empty())
        return DecisionStatus::ready;
    try {
        const auto depth = std::min(maximumDepth, root.machine->submachineDepth);
        root.submachines = std::allocate_shared<SubmachineRun>(
            std::pmr::polymorphic_allocator<SubmachineRun>(root.memory), *root.memory, depth);
        root.submachines->active.reserve(depth);
        root.submachines->pending.reserve(depth);
    } catch (const std::bad_alloc&) {
        return allocationStatus(root.memory);
    } catch (...) {
        return DecisionStatus::callbackFailure;
    }
    const auto status = prepareSubmachines(root, 0, root.active, root.time, context);
    if (status != DecisionStatus::ready)
        return status;
    publishSubmachines(root, 0);
    refreshMissionInputs(root);
    return DecisionStatus::ready;
}

DecisionStatus prepareSubmachines(InstanceStorage& root,
                                  std::size_t scope,
                                  std::size_t destination,
                                  MissionTime time,
                                  WorkContext& context) noexcept {
    if (!root.submachines)
        return DecisionStatus::ready;
    auto& run = *root.submachines;
    const auto* machine = frameAt(root, scope).machine.get();
    auto leaf = destination;
    WorkContext frameContext{context.work, *root.memory};
    // D mounted frames: O(D) storage references and O(D) stack-independent
    // iteration, plus each frame's metered construction and mount lookup.
    // Resources are siblings under the root byte cap, so allocators do not
    // recurse through the active path. Pending frames share that cap.
    while (const auto* mount = findMount(*machine, leaf, context.work)) {
        if (run.pending.size() >= run.maximumDepth - scope)
            return DecisionStatus::depthLimit;
        if (!context.work.consume(3))
            return DecisionStatus::workLimit;
        const auto& limits = mount->limits;
        auto opened = openFrame(
            mount->definition,
            {0, limits.maximumBytes, limits.maximumScratchBytes, limits.maximumActiveTimers},
            frameContext,
            time);
        if (opened.status != DecisionStatus::ready)
            return opened.status;
        auto& instance = *opened.instance;
        leaf = instance.active;
        machine = instance.machine.get();
        run.pending.push_back({std::move(opened.instance), mount});
        if (terminalLeaf(*machine, leaf))
            return context.work.consume(mount->outputs.size() + 1) ? DecisionStatus::ready
                                                                   : DecisionStatus::workLimit;
    }
    return context.work.exhausted() ? DecisionStatus::workLimit : DecisionStatus::ready;
}

void publishCompletion(InstanceStorage& root) noexcept {
    auto& frames = root.submachines->active;
    const auto& child = frames.back();
    auto& parent = frameAt(root, frames.size() - 1);
    // O(P) prevalidated output copies, O(1) scratch. The completion slot
    // belongs to the parent frame and never consumes an external queue slot.
    for (const auto& port : child.mount->outputs)
        parent.facts[port.parentSlot] = child.instance->facts[port.childSlot];
    parent.completion = child.mount->completed;
    frames.pop_back();
}

void publishSubmachines(InstanceStorage& root, std::size_t scope) noexcept {
    if (!root.submachines)
        return;
    auto& run = *root.submachines;
    run.active.resize(scope);
    for (auto& frame : run.pending)
        run.active.push_back(std::move(frame));
    run.pending.clear();
    if (!run.active.empty()) {
        const auto& child = *run.active.back().instance;
        if (terminalLeaf(*child.machine, child.active))
            publishCompletion(root);
    }
}

void refreshMissionInputs(InstanceStorage& root) noexcept {
    if (!root.submachines)
        return;
    auto& run = *root.submachines;
    run.nextDeadline = nextDeadline(root);
    run.deadlineScope = 0;
    run.completionScope = root.completion ? std::optional<std::size_t>{0} : std::nullopt;
    run.activeTimers = root.timers.size();
    // D active frames: O(D) metered refresh and O(1) cached state. The
    // regular idle tick and the choice of input both remain O(1).
    for (std::size_t index = 0; index < run.active.size(); ++index) {
        const auto& instance = *run.active[index].instance;
        run.activeTimers += instance.timers.size();
        const auto deadline = nextDeadline(instance);
        if (deadline && (!run.nextDeadline || *deadline < *run.nextDeadline)) {
            run.nextDeadline = deadline;
            run.deadlineScope = index + 1;
        }
        if (!run.completionScope && instance.completion)
            run.completionScope = index + 1;
    }
}

std::optional<MissionInput> selectMissionInput(InstanceStorage& root, MissionTime time) noexcept {
    const auto* frames = root.submachines.get();
    // A confirmed action may unblock an exit awaiting its release. Process
    // its result before a child completion that could attempt that exit.
    if (root.action && root.action->outcome)
        return MissionInput{
            {*root.action->outcome, {}}, root.action->scope, MissionInputSource::action};
    if (frames && frames->completionScope) {
        const auto scope = *frames->completionScope;
        const auto& frame = frameAt(root, scope);
        return MissionInput{{*frame.completion, {}}, scope, MissionInputSource::completion};
    }
    const auto earliest = frames ? frames->nextDeadline : nextDeadline(root);
    if (earliest && *earliest <= time) {
        const auto deadlineScope = frames ? frames->deadlineScope : 0;
        const auto& frame = frameAt(root, deadlineScope);
        const auto& timer = frame.machine->timers[frame.timers[frame.nextTimer].definition];
        return MissionInput{{timer.event, {}},
                            deadlineScope,
                            MissionInputSource::deadline,
                            frame.nextTimer,
                            timer.ordinal};
    }
    if (root.count)
        return MissionInput{root.queue[root.head], 0, MissionInputSource::external};
    return {};
}

std::size_t
routeMissionInput(const InstanceStorage& root, MissionInput& input, WorkBudget& work) noexcept {
    auto scope = input.sourceDepth;
    if (!root.submachines || input.source == MissionInputSource::action)
        return scope;
    const auto& frames = root.submachines->active;
    while (scope < frames.size()) {
        const auto& child = frames[scope];
        // Even an empty port table consumes a visit credit.
        if (!work.consume(1))
            break;
        const auto translated = mapInput(*child.mount, input.event.id, work);
        if (!translated)
            break;
        input.event.id = *translated;
        ++scope;
    }
    return scope;
}

void consumeMissionInput(InstanceStorage& root,
                         const MissionInput& input,
                         std::size_t worker,
                         MissionTime time) noexcept {
    auto& source = frameAt(root, input.sourceDepth);
    switch (input.source) {
        case MissionInputSource::external:
            source.head = (source.head + 1) % source.queue.size();
            --source.count;
            break;
        case MissionInputSource::deadline:
            if (input.sourceDepth != worker)
                commitTimers(source, {}, input.timerIndex, time);
            break;
        case MissionInputSource::completion:
            source.completion.reset();
            break;
        case MissionInputSource::action:
            root.action->outcome.reset();
            break;
    }
}
}
