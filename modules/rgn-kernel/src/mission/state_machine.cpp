// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/machine_storage.h"
#include "detail/setup.h"

namespace rgn {
namespace {
using namespace mission_detail;

template <class Change>
void changeSetup(bool& busy,
                 DecisionStatus& status,
                 const QuotaResource& memory,
                 Change change) noexcept {
    busy = true;
    LeaveSetup leave{busy};
    try {
        change();
    } catch (const std::bad_alloc&) {
        if (status == DecisionStatus::ready)
            status = allocationStatus(&memory);
    } catch (...) {
        if (status == DecisionStatus::ready)
            status = DecisionStatus::callbackFailure;
    }
}

template <class Entry>
bool sortDeclarations(std::pmr::vector<Entry>& entries, WorkBudget& work) noexcept {
    if (!chargeSort(entries.size(), work))
        return false;
    std::ranges::sort(entries, {}, &Entry::id);
    return std::ranges::adjacent_find(entries, {}, &Entry::id) == entries.end();
}

bool resolveTimers(MachineStorage& machine, WorkBudget& work) noexcept {
    for (auto& timer : machine.timers) {
        const auto state = findSlot(machine.states, timer.owner, work);
        const auto event = findSlot(machine.events, timer.event, work);
        if (!state || !event || machine.states[*state].terminal
            || machine.events[*event].kind != MissionValueKind::unit
            || machine.events[*event].origin != MissionEventOrigin::external)
            return false;
        timer.ownerSlot = *state;
    }
    if (!chargeSort(machine.timers.size(), work))
        return false;
    std::ranges::sort(machine.timers, {}, &TimerEntry::ownerSlot);
    return true;
}

bool resolveTransition(MachineStorage& data, TransitionEntry& entry, WorkBudget& work) noexcept {
    const auto& transition = entry.transition;
    const auto origin = findSlot(data.states, transition.from, work);
    const auto destination = findSlot(data.states, transition.to, work);
    const auto event = findSlot(data.events, transition.event, work);
    if (!origin || !destination || !event || data.states[*origin].terminal)
        return false;
    if (entry.action != noState && data.states[*destination].terminal
        && data.parent(*destination) == noState)
        return false;
    if (transition.entry == MissionEntry::history
        && (data.hierarchy.empty() || data.hierarchy[*destination].historySlot == noState))
        return false;
    entry.destination = *destination;
    if (transition.match) {
        auto kind = data.events[*event].kind;
        if (transition.match->source) {
            entry.matchFact = findSlot(data.facts, *transition.match->source, work);
            if (!entry.matchFact)
                return false;
            kind = data.facts[*entry.matchFact].kind;
        }
        if (!accepts(kind, transition.match->equals))
            return false;
    }
    for (auto index = entry.firstWrite; index < entry.lastWrite; ++index) {
        auto& write = data.writes[index];
        const auto slot = findSlot(data.facts, write.write.id, work);
        if (!slot || (write.write.value && !accepts(data.facts[*slot].kind, *write.write.value)))
            return false;
        write.slot = *slot;
    }
    return true;
}

DecisionStatus compile(MachineStorage& data,
                       MissionStateId initial,
                       std::size_t maximumNesting,
                       WorkBudget& work) {
    auto refusal = [&] {
        return work.exhausted() ? DecisionStatus::workLimit : DecisionStatus::invalidInput;
    };
    if (!sortDeclarations(data.states, work) || !sortDeclarations(data.events, work)
        || !sortDeclarations(data.facts, work))
        return refusal();
    const auto start = findSlot(data.states, initial, work);
    if (!start)
        return refusal();
    data.initial = *start;
    const auto hierarchy = compileHierarchy(data, maximumNesting, work);
    if (hierarchy != DecisionStatus::ready)
        return hierarchy;
    const auto actions = compileActionBindings(data, work);
    if (actions != DecisionStatus::ready)
        return actions;
    const auto mounts = compileSubmachines(data, work);
    if (mounts != DecisionStatus::ready)
        return mounts;
    if (!resolveTimers(data, work))
        return refusal();
    for (auto& entry : data.transitions) {
        if (!resolveTransition(data, entry, work))
            return refusal();
    }
    if (!chargeSort(data.transitions.size(), work))
        return refusal();
    // T transitions occupy O(T) retained records, even on sparse graphs.
    // O(T log T) sorting with a total order avoids a second T-entry stable
    // sort buffer. Ordinal order breaks equal priorities deterministically.
    std::ranges::sort(data.transitions, [](const auto& left, const auto& right) {
        if (left.key() != right.key())
            return left.key() < right.key();
        if (left.transition.priority != right.transition.priority)
            return left.transition.priority > right.transition.priority;
        return left.ordinal < right.ordinal;
    });
    return DecisionStatus::ready;
}
}

StateMachine::StateMachine(std::shared_ptr<const MachineStorage> data) noexcept
    : data_(std::move(data)) {}

std::uint64_t StateMachine::revision() const noexcept {
    return data_->revision;
}

StateMachineBuilder::StateMachineBuilder(std::uint64_t revision,
                                         StateMachineLimits limits,
                                         WorkContext& context)
    : limits_(limits), work_(context.work) {
    if (!work_.consume(1)) {
        status_ = DecisionStatus::workLimit;
        return;
    }
    status_ = allocateSetup(limits_.maximumBytes, context.memory, memory_, data_);
    if (data_)
        data_->revision = revision;
}

bool StateMachineBuilder::enter() noexcept {
    if ((sealed_ || busy_) && status_ == DecisionStatus::ready)
        status_ = DecisionStatus::invalidInput;
    return status_ == DecisionStatus::ready;
}

bool StateMachineBuilder::reserve(std::size_t size, std::size_t limit, std::size_t count) noexcept {
    if (count > limit - size)
        status_ = DecisionStatus::nodeLimit;
    else if (!work_.consume(count))
        status_ = DecisionStatus::workLimit;
    return status_ == DecisionStatus::ready;
}

StateMachineBuilder& StateMachineBuilder::initial(MissionStateId id) noexcept {
    if (!enter())
        return *this;
    if (initial_)
        status_ = DecisionStatus::invalidInput;
    else if (reserve(0, 1))
        initial_ = id;
    return *this;
}

StateMachineBuilder& StateMachineBuilder::state(MissionStateId id, bool terminal) noexcept {
    return declareState(id, terminal, {}, {}, MissionHistory::none);
}

StateMachineBuilder&
StateMachineBuilder::child(MissionStateId parent, MissionStateId id, bool terminal) noexcept {
    return declareState(id, terminal, parent, {}, MissionHistory::none);
}

StateMachineBuilder& StateMachineBuilder::compound(MissionStateId id,
                                                   MissionStateId initialChild,
                                                   MissionHistory history,
                                                   std::optional<MissionStateId> parent) noexcept {
    return declareState(id, false, parent, initialChild, history);
}

StateMachineBuilder& StateMachineBuilder::declareState(MissionStateId id,
                                                       bool terminal,
                                                       std::optional<MissionStateId> parent,
                                                       std::optional<MissionStateId> initialChild,
                                                       MissionHistory history) noexcept {
    if (!enter())
        return *this;
    if (history < MissionHistory::none || history > MissionHistory::deep)
        status_ = DecisionStatus::invalidInput;
    else if (reserve(data_->states.size(), limits_.maximumStates))
        changeSetup(busy_, status_, *memory_, [&] {
            data_->states.push_back({id, terminal});
            if (parent || initialChild)
                data_->hierarchyDeclarations.push_back({id, parent, initialChild, history});
        });
    return *this;
}

StateMachineBuilder& StateMachineBuilder::event(MissionEventId id, MissionValueKind kind) noexcept {
    if (!enter())
        return *this;
    if (!validKind(kind))
        status_ = DecisionStatus::invalidInput;
    else if (reserve(data_->events.size(), limits_.maximumEvents))
        changeSetup(busy_, status_, *memory_, [&] { data_->events.push_back({id, kind}); });
    return *this;
}

StateMachineBuilder&
StateMachineBuilder::after(MissionStateId owner, MissionEventId event, MissionTime delay) noexcept {
    if (!enter())
        return *this;
    if (delay <= MissionTime::zero())
        status_ = DecisionStatus::invalidInput;
    else if (reserve(data_->timers.size(), limits_.maximumTimers))
        changeSetup(busy_, status_, *memory_, [&] {
            data_->timers.push_back({owner, event, delay, data_->timers.size()});
        });
    return *this;
}

StateMachineBuilder& StateMachineBuilder::fact(MissionFactId id,
                                               MissionValueKind kind,
                                               std::optional<MissionValue> initial) noexcept {
    if (!enter())
        return *this;
    if (!validKind(kind) || (initial && !accepts(kind, *initial)))
        status_ = DecisionStatus::invalidInput;
    else if (reserve(data_->facts.size(), limits_.maximumFacts))
        changeSetup(busy_, status_, *memory_, [&] { data_->facts.push_back({id, kind, initial}); });
    return *this;
}

StateMachineBuilder& StateMachineBuilder::mount(const MissionSubmachine& specification) noexcept {
    if (!enter())
        return *this;
    if (!specification.definition.data_)
        status_ = DecisionStatus::invalidInput;
    else if (reserve(data_->mounts.size(), limits_.maximumSubmachines)
             && reserve(ports_, limits_.maximumPorts, specification.inputs.size())
             && reserve(ports_ + specification.inputs.size(),
                        limits_.maximumPorts,
                        specification.outputs.size())) {
        changeSetup(busy_, status_, *memory_, [&] {
            data_->mounts.emplace_back(specification, specification.definition.data_, *memory_);
            ports_ += specification.inputs.size() + specification.outputs.size();
        });
    }
    return *this;
}

StateMachineBuilder&
StateMachineBuilder::transition(MissionTransition transition,
                                std::span<const MissionFactWrite> writes) noexcept {
    return declareTransition(std::move(transition), writes, nullptr);
}

StateMachineBuilder& StateMachineBuilder::act(MissionTransition transition,
                                              const MissionActionBinding& action,
                                              std::span<const MissionFactWrite> writes) noexcept {
    return declareTransition(std::move(transition), writes, &action);
}

StateMachineBuilder&
StateMachineBuilder::declareTransition(MissionTransition transition,
                                       std::span<const MissionFactWrite> writes,
                                       const MissionActionBinding* action) noexcept {
    if (!enter())
        return *this;
    if ((action && !action->plan.data_) || (transition.guard && !transition.guard->data_)
        || (transition.entry != MissionEntry::initial && transition.entry != MissionEntry::history))
        status_ = DecisionStatus::invalidInput;
    else if (reserve(data_->transitions.size(), limits_.maximumTransitions)
             && reserve(data_->writes.size(), limits_.maximumWrites, writes.size())
             && (!action
                 || (reserve(data_->actions.size(), limits_.maximumActionBindings)
                     && reserve(
                         actionOutputs_, limits_.maximumActionOutputs, action->outputs.size())))) {
        changeSetup(busy_, status_, *memory_, [&] {
            const auto firstWrite = data_->writes.size();
            // W writes: O(W) amortized incremental construction. Each write
            // is owned once and a transition retains a contiguous range.
            for (const auto& write : writes)
                data_->writes.push_back({write});
            const auto actionIndex = action ? data_->actions.size() : noState;
            if (action) {
                data_->actions.emplace_back(*action, action->plan.data_, *memory_);
                actionOutputs_ += action->outputs.size();
            }
            data_->transitions.push_back({std::move(transition),
                                          data_->transitions.size(),
                                          firstWrite,
                                          data_->writes.size(),
                                          0,
                                          {},
                                          actionIndex});
        });
    }
    return *this;
}

StateMachineBuild StateMachineBuilder::build() noexcept {
    if (!enter())
        return {status_, {}};
    sealed_ = true;
    if (!work_.consume(1))
        return {status_ = DecisionStatus::workLimit, {}};
    if (!initial_)
        return {status_ = DecisionStatus::invalidInput, {}};
    // Seal before compilation, including while an upstream allocator runs.
    changeSetup(busy_, status_, *memory_, [&] {
        const auto compiled = compile(*data_, *initial_, limits_.maximumNesting, work_);
        if (status_ == DecisionStatus::ready)
            status_ = compiled;
    });
    if (status_ != DecisionStatus::ready)
        return {status_, {}};
    return {DecisionStatus::ready, StateMachine(std::move(data_))};
}
}
