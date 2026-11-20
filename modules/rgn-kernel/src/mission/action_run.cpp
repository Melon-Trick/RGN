// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/action_storage.h"
#include "detail/machine_storage.h"
#include "detail/setup.h"

namespace rgn {
using namespace mission_detail;
namespace {
bool active(const ActionNodeState& state) noexcept {
    return state.phase == ActionLeafPhase::issued || state.phase == ActionLeafPhase::accepted;
}

MissionActionPhase currentPhase(const ActionRunStorage& run) noexcept {
    if (run.stopOutcome)
        return run.active == 0 ? *run.stopOutcome : MissionActionPhase::stopping;
    return run.nodes.front().remaining == 0 ? MissionActionPhase::succeeded
                                            : MissionActionPhase::running;
}

MissionActionOrder
makeOrder(const ActionRunStorage& run, std::size_t index, MissionActionCommand command) noexcept {
    const auto& node = run.plan->nodes[index];
    return {command, {run.scope, run.nodes[index].attempt, index}, node.action, node.input};
}

void publishSuccess(ActionRunStorage& run, std::size_t index, MissionValue output) noexcept {
    auto& leaf = run.nodes[index];
    leaf.phase = ActionLeafPhase::succeeded;
    leaf.result = output;
    auto current = index;
    // H ancestors: O(H) updates and O(1) scratch. A finished subtree
    // advances its sequence cursor directly to the next sibling.
    for (;;) {
        auto& state = run.nodes[current];
        --state.remaining;
        if (current == 0)
            return;
        const auto& child = run.plan->nodes[current];
        if (state.remaining == 0
            && run.plan->nodes[child.parent].operation == ActionPlanStorage::Operation::sequence)
            run.nodes[child.parent].nextChild = child.end;
        current = child.parent;
    }
}

bool validReceipt(const ActionNodeState& leaf,
                  const ActionSchema& schema,
                  const MissionActionReceipt& receipt) noexcept {
    using enum MissionActionReceiptKind;
    if (receipt.kind == succeeded)
        return leaf.phase == ActionLeafPhase::accepted && receipt.value
               && accepts(schema.output, *receipt.value);
    if (receipt.value)
        return false;
    switch (receipt.kind) {
        case accepted:
        case rejected:
            return leaf.phase == ActionLeafPhase::issued;
        case failed:
            return leaf.phase == ActionLeafPhase::accepted;
        case cancelled:
            return leaf.stopSent;
        default:
            return false;
    }
}
}

MissionActionOpen MissionActionPlan::open(MissionActionScope scope,
                                          MissionActionRunLimits limits,
                                          WorkContext& context) const noexcept {
    const auto plan = data_;
    if (!plan)
        return {DecisionStatus::invalidInput, {}};
    if (!context.work.consume(1) || !context.work.consume(plan->nodes.size())
        || !context.work.consume(plan->resourceCount))
        return {DecisionStatus::workLimit, {}};
    std::shared_ptr<QuotaResource> memory;
    std::shared_ptr<ActionRunStorage> run;
    const auto status = allocateSetup(limits.maximumBytes, context.memory, memory, run);
    if (status != DecisionStatus::ready)
        return {status, {}};
    try {
        run->plan = plan;
        run->scope = scope;
        run->maximumConcurrent = limits.maximumConcurrent;
        run->memory = memory.get();
        // N nodes and R resources: O(N + R) bytes and setup, all charged
        // under this run's PMR cap. Orders and receipts allocate nothing.
        run->nodes.resize(plan->nodes.size());
        run->claimed.resize(plan->resourceCount);
        for (std::size_t index = 0; index < plan->nodes.size(); ++index) {
            run->nodes[index].remaining = plan->nodes[index].leaves;
            run->nodes[index].nextChild = index + 1;
        }
    } catch (const QuotaResource::LimitExceeded&) {
        return {DecisionStatus::memoryLimit, {}};
    } catch (const std::bad_alloc&) {
        return {allocationStatus(memory.get()), {}};
    } catch (...) {
        return {DecisionStatus::callbackFailure, {}};
    }
    return {DecisionStatus::ready, MissionActionRun(std::move(run))};
}

MissionActionRun::MissionActionRun(std::shared_ptr<ActionRunStorage> data) noexcept
    : data_(std::move(data)) {}

MissionActionPoll MissionActionRun::next(WorkBudget& work) noexcept {
    auto& run = *data_;
    const auto state = currentPhase(run);
    MissionActionPoll poll{DecisionStatus::ready, state, MissionActionWait::none, {}};
    if (!work.consume(1)) {
        poll.status = DecisionStatus::workLimit;
        return poll;
    }
    if (state == MissionActionPhase::stopping) {
        for (auto index = run.stopCursor; index < run.nodes.size(); ++index) {
            if (!work.consume(1)) {
                poll.status = DecisionStatus::workLimit;
                return poll;
            }
            auto& leaf = run.nodes[index];
            if (!active(leaf) || leaf.stopSent)
                continue;
            leaf.stopSent = true;
            run.stopCursor = index + 1;
            poll.order = makeOrder(run, index, MissionActionCommand::stop);
            return poll;
        }
        run.stopCursor = run.nodes.size();
        poll.wait = MissionActionWait::receipt;
        return poll;
    }
    if (state != MissionActionPhase::running)
        return poll;
    if (run.active >= run.maximumConcurrent) {
        poll.wait = MissionActionWait::concurrency;
        return poll;
    }
    // A complete unsuccessful scan remains valid until a terminal receipt
    // frees a claim or completes a branch. Polling that wait costs O(1)
    // work and O(1) retained bytes; an exhausted scan is never cached.
    if (run.cachedWait) {
        poll.wait = *run.cachedWait;
        return poll;
    }
    const auto selected = chooseAction(run, work);
    if (work.exhausted()) {
        poll.status = DecisionStatus::workLimit;
        return poll;
    }
    poll.wait = selected.wait;
    if (!selected.invocation) {
        run.cachedWait = selected.wait;
        return poll;
    }
    if (run.sequence == std::numeric_limits<std::uint64_t>::max()) {
        poll.status = DecisionStatus::refused;
        return poll;
    }
    const auto index = *selected.invocation;
    const auto& schema = run.plan->actions[run.plan->nodes[index].schema];
    const auto claims = claimRange(*run.plan, schema);
    if (!work.consume(claims.size())) {
        poll.status = DecisionStatus::workLimit;
        return poll;
    }
    // The complete claim set is now funded and known to be free.
    for (const auto& claim : claims)
        run.claimed[claim.slot] = true;
    auto& leaf = run.nodes[index];
    leaf.phase = ActionLeafPhase::issued;
    leaf.attempt = ++run.sequence;
    ++run.active;
    poll.order = makeOrder(run, index, MissionActionCommand::start);
    return poll;
}

DecisionStatus MissionActionRun::receive(MissionActionReceipt receipt, WorkBudget& work) noexcept {
    if (!work.consume(1))
        return DecisionStatus::workLimit;
    auto& run = *data_;
    const auto index = receipt.ticket.invocation;
    if (receipt.ticket.scope != run.scope || index >= run.nodes.size())
        return DecisionStatus::invalidInput;
    auto& leaf = run.nodes[index];
    if (!active(leaf) || leaf.attempt != receipt.ticket.attempt)
        return DecisionStatus::invalidInput;
    const auto& schema = run.plan->actions[run.plan->nodes[index].schema];
    if (!validReceipt(leaf, schema, receipt))
        return DecisionStatus::invalidInput;
    using enum MissionActionReceiptKind;
    if (receipt.kind == accepted) {
        leaf.phase = ActionLeafPhase::accepted;
        return DecisionStatus::ready;
    }
    const auto claims = claimRange(*run.plan, schema);
    if (!work.consume(claims.size()))
        return DecisionStatus::workLimit;
    if (receipt.kind == succeeded) {
        for (auto current = index;; current = run.plan->nodes[current].parent) {
            if (!work.consume(2))
                return DecisionStatus::workLimit;
            if (current == 0)
                break;
        }
    }
    // Terminal receipt releases its claims and commits its typed result in
    // one step. The active phase and ticket check prevent double release.
    for (const auto& claim : claims)
        run.claimed[claim.slot] = false;
    --run.active;
    run.cachedWait.reset();
    if (receipt.kind == succeeded)
        publishSuccess(run, index, *receipt.value);
    else if (receipt.kind == cancelled)
        leaf.phase = ActionLeafPhase::interrupted;
    else {
        leaf.phase = ActionLeafPhase::failed;
        if (!run.stopOutcome)
            run.stopOutcome = MissionActionPhase::failed;
    }
    return DecisionStatus::ready;
}

DecisionStatus MissionActionRun::cancel(WorkBudget& work) noexcept {
    if (!work.consume(1))
        return DecisionStatus::workLimit;
    auto& run = *data_;
    const auto current = currentPhase(run);
    if (current == MissionActionPhase::stopping)
        return DecisionStatus::ready;
    if (current != MissionActionPhase::running)
        return DecisionStatus::refused;
    run.stopOutcome = MissionActionPhase::cancelled;
    return DecisionStatus::ready;
}

DecisionStatus MissionActionRun::resume(WorkBudget& work) noexcept {
    auto& run = *data_;
    if (currentPhase(run) != MissionActionPhase::cancelled)
        return DecisionStatus::refused;
    if (!work.consume(run.nodes.size()) || !work.consume(run.nodes.size()))
        return DecisionStatus::workLimit;
    // N nodes: O(N) work across validation and reset, O(1) scratch.
    // Successful invocations, cursors and the attempt counter are preserved.
    for (std::size_t index = 0; index < run.nodes.size(); ++index) {
        const auto phase = run.nodes[index].phase;
        if (phase == ActionLeafPhase::failed
            || (phase == ActionLeafPhase::interrupted
                && !run.plan->actions[run.plan->nodes[index].schema].resumable))
            return DecisionStatus::refused;
    }
    for (auto& state : run.nodes) {
        if (state.phase == ActionLeafPhase::interrupted) {
            state.phase = ActionLeafPhase::pending;
            state.stopSent = false;
        }
    }
    run.stopCursor = 0;
    run.stopOutcome.reset();
    run.cachedWait.reset();
    return DecisionStatus::ready;
}

MissionActionPhase MissionActionRun::phase() const noexcept {
    return currentPhase(*data_);
}

MissionActionStatistics MissionActionRun::statistics() const noexcept {
    return {data_->active,
            data_->plan->nodes.front().leaves - data_->nodes.front().remaining,
            data_->memory->resident(),
            data_->memory->peak()};
}

std::optional<MissionValue> MissionActionRun::result(std::size_t invocation) const noexcept {
    return invocation < data_->nodes.size() ? data_->nodes[invocation].result : std::nullopt;
}
}
