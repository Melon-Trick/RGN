// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "action_binding.h"
#include "action_storage.h"
#include "machine_storage.h"
#include "setup.h"
#include <array>

namespace rgn::mission_detail {
BoundAction::BoundAction(const MissionActionBinding& binding,
                         std::shared_ptr<const ActionPlanStorage> definition,
                         std::pmr::memory_resource& memory)
    : limits(binding.limits), succeeded(binding.succeeded), failed(binding.failed),
      cancelled(binding.cancelled), plan(std::move(definition)), outputs(&memory) {
    outputs.reserve(binding.outputs.size());
    for (const auto& output : binding.outputs)
        outputs.push_back({output});
}

MissionActionOpen BoundAction::open(MissionActionScope scope, WorkContext& context) const noexcept {
    return MissionActionPlan(plan).open(scope, limits, context);
}

namespace {
bool resolveOutputs(MachineStorage& machine, BoundAction& action, WorkBudget& work) noexcept {
    const auto& plan = *action.plan;
    // P outputs: O(P log F + P log P) setup work for F facts and O(P)
    // retained slots. Publication copies the bounded values in O(P).
    for (auto& output : action.outputs) {
        const auto invocation = output.declaration.invocation;
        const auto fact = findSlot(machine.facts, output.declaration.fact, work);
        if (!fact || invocation >= plan.nodes.size())
            return false;
        const auto& node = plan.nodes[invocation];
        if (node.operation != ActionPlanStorage::Operation::invoke
            || plan.actions[node.schema].output != machine.facts[*fact].kind)
            return false;
        output.slot = *fact;
    }
    if (!chargeSort(action.outputs.size(), work))
        return false;
    std::ranges::sort(action.outputs, {}, &BoundActionOutput::slot);
    return std::ranges::adjacent_find(action.outputs, {}, &BoundActionOutput::slot)
           == action.outputs.end();
}
}

DecisionStatus compileActionBindings(MachineStorage& machine, WorkBudget& work) noexcept {
    machine.requiresActionOwner = !machine.actions.empty();
    const auto refuse = [&] {
        return work.exhausted() ? DecisionStatus::workLimit : DecisionStatus::invalidInput;
    };
    for (auto& action : machine.actions) {
        if (action.succeeded == action.failed || action.succeeded == action.cancelled
            || action.failed == action.cancelled)
            return DecisionStatus::invalidInput;
        for (const auto id : std::array{action.succeeded, action.failed, action.cancelled}) {
            const auto event = findSlot(machine.events, id, work);
            if (!event || machine.events[*event].kind != MissionValueKind::unit)
                return refuse();
            machine.events[*event].origin = MissionEventOrigin::action;
        }
        if (!resolveOutputs(machine, action, work))
            return refuse();
    }
    return DecisionStatus::ready;
}
}
