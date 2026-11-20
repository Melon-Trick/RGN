// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/mission_step.h"
#include "detail/setup.h"

namespace rgn {
using namespace mission_detail;

OpenedFrame mission_detail::openFrame(std::shared_ptr<const MachineStorage> machine,
                                      MissionInstanceLimits limits,
                                      WorkContext& context,
                                      MissionTime start) noexcept {
    if (!machine || start < MissionTime::zero())
        return {DecisionStatus::invalidInput, {}};
    if (!context.work.consume(1) || !context.work.consume(limits.maximumQueuedEvents)
        || !context.work.consume(machine->facts.size())
        || !context.work.consume(machine->historySlots))
        return {DecisionStatus::workLimit, {}};
    std::shared_ptr<QuotaResource> memory;
    std::shared_ptr<InstanceStorage> instance;
    const auto status = allocateSetup(limits.maximumBytes, context.memory, memory, instance);
    if (status != DecisionStatus::ready)
        return {status, {}};
    if (limits.maximumQueuedEvents > instance->queue.max_size())
        return {DecisionStatus::memoryLimit, {}};
    try {
        instance->machine = machine;
        instance->active = machine->initial;
        instance->time = start;
        instance->maximumScratchBytes = limits.maximumScratchBytes;
        instance->maximumActiveTimers =
            std::min(limits.maximumActiveTimers, machine->timers.size());
        instance->memory = memory.get();
        // F facts, Q queued events: O(F + Q) initialization and retained
        // arrays, plus one shared pointer to the definition. The buffers
        // never grow during live steps or writes.
        instance->queue.resize(limits.maximumQueuedEvents);
        instance->history.resize(machine->historySlots, noState);
        instance->timers.reserve(instance->maximumActiveTimers);
        instance->facts.reserve(machine->facts.size());
        for (const auto& fact : machine->facts)
            instance->facts.push_back(fact.initial);
        const StateChange entry{instance->active, noState};
        const auto schedule = prepareTimers(*instance, entry, noState, start, context.work);
        if (schedule != DecisionStatus::ready)
            return {schedule, {}};
        commitTimers(*instance, entry, noState, start);
    } catch (const QuotaResource::LimitExceeded&) {
        return {DecisionStatus::memoryLimit, {}};
    } catch (const std::bad_alloc&) {
        return {allocationStatus(memory.get()), {}};
    } catch (...) {
        return {DecisionStatus::callbackFailure, {}};
    }
    return {DecisionStatus::ready, std::move(instance)};
}

MissionOpen StateMachine::open(MissionInstanceLimits limits,
                               WorkContext& context,
                               MissionTime start,
                               std::optional<std::uint64_t> actionOwner) const noexcept {
    if (data_ && data_->requiresActionOwner && !actionOwner)
        return {DecisionStatus::invalidInput, {}};
    auto opened = openFrame(data_, limits, context, start);
    if (opened.status != DecisionStatus::ready)
        return {opened.status, {}};
    const auto mounted = openSubmachines(*opened.instance, limits.maximumSubmachineDepth, context);
    if (mounted != DecisionStatus::ready)
        return {mounted, {}};
    opened.instance->actionOwner = actionOwner;
    return {DecisionStatus::ready, MissionInstance(std::move(opened.instance))};
}

MissionInstance::MissionInstance(std::shared_ptr<InstanceStorage> data) noexcept
    : data_(std::move(data)) {}

MissionStateId MissionInstance::state() const noexcept {
    return data_->machine->states[data_->active].id;
}

bool MissionInstance::terminal() const noexcept {
    return terminalLeaf(*data_->machine, data_->active);
}

std::uint64_t MissionInstance::revision() const noexcept {
    return data_->machine->revision;
}

MissionInstanceStatistics MissionInstance::statistics() const noexcept {
    const auto* children = data_->submachines.get();
    return {data_->count,
            data_->memory->resident(),
            data_->memory->peak(),
            children ? children->activeTimers : data_->timers.size(),
            children ? children->nextDeadline : nextDeadline(*data_)};
}

MissionPostStatus MissionInstance::post(MissionEvent event, WorkBudget& work) noexcept {
    if (data_->advancing)
        return MissionPostStatus::busy;
    if (terminal())
        return MissionPostStatus::terminal;
    if (data_->count == data_->queue.size())
        return MissionPostStatus::queueFull;
    const auto slot = findSlot(data_->machine->events, event.id, work);
    if (work.exhausted())
        return MissionPostStatus::workLimit;
    if (!slot || !accepts(data_->machine->events[*slot].kind, event.value)
        || data_->machine->events[*slot].origin != MissionEventOrigin::external)
        return MissionPostStatus::invalidInput;
    // O(1) queue publication, with no allocation or movement of older events.
    data_->queue[data_->tail] = event;
    data_->tail = (data_->tail + 1) % data_->queue.size();
    ++data_->count;
    return MissionPostStatus::accepted;
}

MissionFactReading MissionInstance::fact(MissionFactId id, WorkBudget& work) const noexcept {
    const auto slot = findSlot(data_->machine->facts, id, work);
    if (!slot)
        return {work.exhausted() ? DecisionStatus::workLimit : DecisionStatus::invalidInput, {}};
    return {DecisionStatus::ready, data_->facts[*slot]};
}

DecisionStatus MissionInstance::setFact(MissionFactWrite write, WorkBudget& work) noexcept {
    if (data_->advancing || terminal())
        return DecisionStatus::refused;
    const auto slot = findSlot(data_->machine->facts, write.id, work);
    if (!slot)
        return work.exhausted() ? DecisionStatus::workLimit : DecisionStatus::invalidInput;
    if (write.value && !accepts(data_->machine->facts[*slot].kind, *write.value))
        return DecisionStatus::invalidInput;
    data_->facts[*slot] = write.value;
    return DecisionStatus::ready;
}

MissionStep MissionInstance::advance(MissionTime time,
                                     MissionObservation& observation,
                                     WorkContext& context) noexcept {
    const auto startWork = context.work.used();
    MissionStep step{MissionOutcome::blocked, DecisionStatus::ready, state(), {}, {}, {}, {}};
    auto finish = [&](DecisionStatus status) {
        step.status = status;
        step.statistics.work = context.work.used() - startWork;
        return step;
    };
    if (data_->advancing)
        return finish(DecisionStatus::refused);
    if (time < data_->time)
        return finish(DecisionStatus::invalidInput);
    if (!context.work.consume(1))
        return finish(DecisionStatus::workLimit);
    if (terminal()) {
        step.outcome = MissionOutcome::terminal;
        data_->time = time;
        return finish(DecisionStatus::ready);
    }
    auto input = selectMissionInput(*data_, time);
    if (!input) {
        step.outcome = MissionOutcome::idle;
        data_->time = time;
        return finish(DecisionStatus::ready);
    }

    data_->advancing = true;
    LeaveSetup leave{data_->advancing};
    auto* children = data_->submachines.get();
    struct ClearPending {
        SubmachineRun* children;
        ~ClearPending() {
            if (children)
                children->pending.clear();
        }
    } clear{children};
    step.event = input->event.id;
    step.timer = input->timerOrdinal;
    const auto scope = routeMissionInput(*data_, *input, context.work);
    step.submachineDepth = scope;
    if (context.work.exhausted())
        return finish(DecisionStatus::workLimit);
    auto& worker = frameAt(*data_, scope);
    const auto fired = input->sourceDepth == scope ? input->timerIndex : noState;
    const MissionInstance childView(scope == 0 ? nullptr : children->active[scope - 1].instance);
    const auto& viewInstance = scope == 0 ? *this : childView;
    const auto prepared = prepareMissionStep(
        worker, {viewInstance, input->event, time, step.timer, scope}, observation, fired, context);
    step.statistics.peakScratchBytes = prepared.peakScratchBytes;
    if (prepared.transition)
        step.transition = prepared.transition->ordinal;
    if (prepared.status != DecisionStatus::ready)
        return finish(prepared.status);
    if (input->timerIndex != noState && input->sourceDepth != scope) {
        const auto& source = frameAt(*data_, input->sourceDepth);
        const auto agenda = prepareTimers(source, {}, input->timerIndex, time, context.work);
        if (agenda != DecisionStatus::ready)
            return finish(agenda);
    }
    const auto changed = prepared.stateChange && prepared.stateChange->destination != worker.active;
    auto action = prepareActionChange(*data_,
                                      worker,
                                      prepared.transition,
                                      changed,
                                      input->source == MissionInputSource::action,
                                      scope,
                                      context);
    if (action.status != DecisionStatus::ready)
        return finish(action.status);
    if (children && changed) {
        const auto destination = prepared.stateChange->destination;
        const auto mounted = prepareSubmachines(*data_, scope, destination, time, context);
        if (mounted != DecisionStatus::ready)
            return finish(mounted);
        if (scope != 0 && terminalLeaf(*worker.machine, destination)
            && !context.work.consume(children->active[scope - 1].mount->outputs.size() + 1))
            return finish(DecisionStatus::workLimit);
    }
    const bool refresh = children
                         && (changed || input->source == MissionInputSource::deadline
                             || input->source == MissionInputSource::completion);
    if (refresh
        && (!context.work.consume(children->active.size())
            || !context.work.consume(children->pending.size())))
        return finish(DecisionStatus::workLimit);

    // The input, frame, facts and any replacement path have all been
    // prepared under the same credit. The publication does no allocation.
    consumeMissionInput(*data_, *input, scope, time);
    publishMissionStep(worker, prepared, fired, time);
    if (changed)
        worker.completion.reset();
    if (refresh) {
        if (changed)
            publishSubmachines(*data_, scope);
        refreshMissionInputs(*data_);
    }
    publishActionChange(*data_, std::move(action));
    data_->time = time;
    step.state = state();
    step.outcome = prepared.transition ? MissionOutcome::transitioned : MissionOutcome::ignored;
    return finish(DecisionStatus::ready);
}
}
