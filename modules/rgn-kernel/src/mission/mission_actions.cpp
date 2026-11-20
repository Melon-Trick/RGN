// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/instance_storage.h"
#include "detail/setup.h"

namespace rgn {
using namespace mission_detail;
namespace {
bool terminalAction(MissionActionPhase phase) noexcept {
    return phase == MissionActionPhase::succeeded || phase == MissionActionPhase::failed
           || phase == MissionActionPhase::cancelled;
}

bool fundOutcome(const AttachedAction& action, WorkBudget& work) noexcept {
    return work.consume(action.binding->outputs.size() + 1);
}

void publishOutcome(InstanceStorage& root) noexcept {
    auto& action = *root.action;
    const auto phase = action.run.phase();
    if (!terminalAction(phase))
        return;
    const auto& binding = *action.binding;
    auto& scope = frameAt(root, action.scope);
    // P resolved outputs: O(P) copies and O(1) scratch. The reserved event
    // uses its own slot, so a full host FIFO cannot lose a terminal receipt.
    for (const auto& output : binding.outputs)
        scope.facts[output.slot] = action.run.result(output.declaration.invocation);
    action.outcome = phase == MissionActionPhase::succeeded ? binding.succeeded
                     : phase == MissionActionPhase::failed  ? binding.failed
                                                            : binding.cancelled;
}
}

ActionChange mission_detail::prepareActionChange(InstanceStorage& root,
                                                 const InstanceStorage& worker,
                                                 const TransitionEntry* transition,
                                                 bool changed,
                                                 bool consumesOutcome,
                                                 std::size_t scope,
                                                 WorkContext& context) noexcept {
    const auto* action = root.action.get();
    const auto launches = transition && transition->action != noState;
    const bool retire = action && (launches || (changed && scope <= action->scope));
    if (retire && (!terminalAction(action->run.phase()) || (action->outcome && !consumesOutcome)))
        return {DecisionStatus::refused};
    if (!launches)
        return {DecisionStatus::ready, retire};
    if (!root.actionOwner || root.actionGeneration == std::numeric_limits<std::uint64_t>::max())
        return {DecisionStatus::refused};
    const auto& binding = worker.machine->actions[transition->action];
    WorkContext allocations{context.work, *root.memory};
    auto opened = binding.open({*root.actionOwner, root.actionGeneration + 1}, allocations);
    if (opened.status != DecisionStatus::ready)
        return {opened.status};
    try {
        // The provisional run is fully allocated under the root's cap. The
        // old run remains visible until all other parts of the step can commit.
        auto next = std::allocate_shared<AttachedAction>(
            std::pmr::polymorphic_allocator<AttachedAction>(root.memory),
            AttachedAction{std::move(*opened.run), &binding, scope, {}});
        return {DecisionStatus::ready, retire, std::move(next)};
    } catch (const QuotaResource::LimitExceeded&) {
        return {DecisionStatus::memoryLimit};
    } catch (const std::bad_alloc&) {
        return {DecisionStatus::allocationFailure};
    } catch (...) {
        return {DecisionStatus::callbackFailure};
    }
}

void mission_detail::publishActionChange(InstanceStorage& root, ActionChange change) noexcept {
    if (change.launch) {
        root.action = std::move(change.launch);
        ++root.actionGeneration;
    } else if (change.retire) {
        root.action.reset();
    }
}

MissionActionPoll MissionInstance::nextAction(WorkBudget& work) noexcept {
    auto* action = data_->action.get();
    if (data_->advancing)
        return {DecisionStatus::refused,
                action ? action->run.phase() : MissionActionPhase::idle,
                MissionActionWait::none,
                {}};
    if (!action)
        return {DecisionStatus::ready, MissionActionPhase::idle, MissionActionWait::none, {}};
    return action->run.next(work);
}

MissionActionPhase MissionInstance::actionPhase() const noexcept {
    return data_->action ? data_->action->run.phase() : MissionActionPhase::idle;
}

bool MissionInstance::hasOutstandingAction() const noexcept {
    return data_->action && data_->action->run.statistics().active != 0;
}

DecisionStatus MissionInstance::receiveAction(const MissionActionReceipt& receipt,
                                              WorkBudget& work) noexcept {
    if (data_->advancing || !data_->action)
        return DecisionStatus::refused;
    auto& action = *data_->action;
    if (receipt.kind != MissionActionReceiptKind::accepted && !fundOutcome(action, work))
        return DecisionStatus::workLimit;
    const auto status = action.run.receive(receipt, work);
    if (status == DecisionStatus::ready)
        publishOutcome(*data_);
    return status;
}

DecisionStatus MissionInstance::cancelAction(WorkBudget& work) noexcept {
    if (data_->advancing || !data_->action)
        return DecisionStatus::refused;
    auto& action = *data_->action;
    if (action.run.statistics().active == 0 && !fundOutcome(action, work))
        return DecisionStatus::workLimit;
    const auto status = action.run.cancel(work);
    if (status == DecisionStatus::ready)
        publishOutcome(*data_);
    return status;
}

DecisionStatus MissionInstance::resumeAction(WorkBudget& work) noexcept {
    if (data_->advancing || !data_->action || data_->action->outcome)
        return DecisionStatus::refused;
    auto& action = *data_->action;
    if (!fundOutcome(action, work))
        return DecisionStatus::workLimit;
    const auto status = action.run.resume(work);
    if (status == DecisionStatus::ready)
        publishOutcome(*data_);
    return status;
}
}
