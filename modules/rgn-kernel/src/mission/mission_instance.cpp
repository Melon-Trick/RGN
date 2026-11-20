// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/instance_storage.h"
#include "detail/setup.h"

namespace rgn {
using namespace mission_detail;

MissionOpen StateMachine::open(MissionInstanceLimits limits,
                               WorkContext& context,
                               MissionTime start) const noexcept {
    const auto machine = data_;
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
    } catch (const std::bad_alloc&) {
        return {allocationStatus(memory.get()), {}};
    } catch (...) {
        return {DecisionStatus::callbackFailure, {}};
    }
    return {DecisionStatus::ready, MissionInstance(std::move(instance))};
}

MissionInstance::MissionInstance(std::shared_ptr<InstanceStorage> data) noexcept
    : data_(std::move(data)) {}

MissionStateId MissionInstance::state() const noexcept {
    return data_->machine->states[data_->active].id;
}

bool MissionInstance::terminal() const noexcept {
    return data_->machine->states[data_->active].terminal
           && data_->machine->parent(data_->active) == noState;
}

std::uint64_t MissionInstance::revision() const noexcept {
    return data_->machine->revision;
}

MissionInstanceStatistics MissionInstance::statistics() const noexcept {
    const auto next = data_->nextTimer == noState
                          ? std::nullopt
                          : std::optional{data_->timers[data_->nextTimer].deadline};
    return {
        data_->count, data_->memory->resident(), data_->memory->peak(), data_->timers.size(), next};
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
    if (!slot || !accepts(data_->machine->events[*slot].kind, event.value))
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
    // A cached index makes idle ticks O(1), independent of the number of
    // declared or armed timers. One deadline takes precedence over the FIFO.
    const auto next = data_->nextTimer;
    const auto fired = next != noState && data_->timers[next].deadline <= time ? next : noState;
    if (fired == noState && !data_->count) {
        step.outcome = MissionOutcome::idle;
        data_->time = time;
        return finish(DecisionStatus::ready);
    }

    data_->advancing = true;
    LeaveSetup leave{data_->advancing};
    MissionEvent timerEvent{};
    const MissionEvent* input{};
    if (fired != noState) {
        const auto& declaration = data_->machine->timers[data_->timers[fired].definition];
        timerEvent.id = declaration.event;
        step.timer = declaration.ordinal;
        input = &timerEvent;
    } else {
        input = &data_->queue[data_->head];
    }
    step.event = input->id;
    const auto [selection, peakScratchBytes] =
        selectTransition(*data_, {*this, *input, time, step.timer}, observation, context);
    step.statistics.peakScratchBytes = peakScratchBytes;
    const auto* transition =
        selection.index ? &data_->machine->transitions[*selection.index] : nullptr;
    if (transition)
        step.transition = transition->ordinal;
    if (selection.status != DecisionStatus::ready)
        return finish(selection.status);
    const auto writes = transition ? transition->lastWrite - transition->firstWrite : 0;
    if (!context.work.consume(writes + 1))
        return finish(DecisionStatus::workLimit);
    std::optional<StateChange> change;
    if (transition) {
        change = prepareStateChange(*data_, *transition, context.work);
        if (!change)
            return finish(DecisionStatus::workLimit);
    }
    const auto schedule = prepareTimers(*data_, change, fired, time, context.work);
    if (schedule != DecisionStatus::ready)
        return finish(schedule);

    // W prevalidated writes: O(W) time and O(1) scratch. Fixed-size value
    // copies cannot throw, and no callback runs after this commit boundary.
    step.outcome = MissionOutcome::ignored;
    if (transition) {
        for (auto index = transition->firstWrite; index < transition->lastWrite; ++index) {
            const auto& write = data_->machine->writes[index];
            data_->facts[write.slot] = write.write.value;
        }
        commitStateChange(*data_, *change);
        step.state = state();
        step.outcome = MissionOutcome::transitioned;
    }
    commitTimers(*data_, change, fired, time);
    if (fired == noState) {
        data_->head = (data_->head + 1) % data_->queue.size();
        --data_->count;
    }
    data_->time = time;
    return finish(DecisionStatus::ready);
}
}
