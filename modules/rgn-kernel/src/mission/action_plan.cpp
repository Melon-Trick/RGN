// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../support/preorder_forest.h"
#include "detail/action_storage.h"
#include "detail/machine_storage.h"
#include "detail/setup.h"
#include <numeric>

namespace rgn {
namespace {
using namespace mission_detail;
using Operation = ActionPlanStorage::Operation;

DecisionStatus compileClaims(ActionPlanStorage& data, WorkBudget& work) {
    std::pmr::vector<std::size_t> order(data.claims.get_allocator().resource());
    if (!work.consume(data.claims.size()) || !chargeSort(data.claims.size(), work))
        return DecisionStatus::workLimit;
    order.resize(data.claims.size());
    std::iota(order.begin(), order.end(), std::size_t{});
    // C claims: O(C log C) setup and O(C) auxiliary indices. Retain
    // each schema's contiguous claim list and canonicalize IDs into slots.
    std::ranges::sort(order, {}, [&](std::size_t index) { return data.claims[index].id; });
    std::optional<MissionResourceId> previous;
    for (const auto index : order) {
        auto& claim = data.claims[index];
        if (previous != claim.id) {
            ++data.resourceCount;
            previous = claim.id;
        }
        claim.slot = data.resourceCount - 1;
    }
    for (const auto& schema : data.actions) {
        const auto amount = schema.lastClaim - schema.firstClaim;
        if (!chargeSort(amount, work))
            return DecisionStatus::workLimit;
        auto claims = std::span(data.claims).subspan(schema.firstClaim, amount);
        std::ranges::sort(claims, {}, &ActionClaim::slot);
        if (std::ranges::adjacent_find(claims, {}, &ActionClaim::slot) != claims.end())
            return DecisionStatus::invalidInput;
    }
    return DecisionStatus::ready;
}

DecisionStatus compilePlan(ActionPlanStorage& data, std::size_t depth, WorkBudget& work) {
    if (!work.consume(data.nodes.size()) || !chargeSort(data.actions.size(), work))
        return DecisionStatus::workLimit;
    const auto shape = detail::validatePreorderForest(
        std::span<const ActionPlanStorage::Node>(data.nodes),
        1,
        depth,
        [](const auto& node) { return node.operation == Operation::invoke; },
        [](auto nodes, std::size_t index) {
            return (nodes[index].operation == Operation::invoke) == (nodes[index].end == index + 1);
        });
    if (shape != detail::ForestValidity::valid)
        return DecisionStatus::invalidInput;
    std::ranges::sort(data.actions, {}, &ActionSchema::id);
    if (std::ranges::adjacent_find(data.actions, {}, &ActionSchema::id) != data.actions.end())
        return DecisionStatus::invalidInput;
    for (auto index = data.nodes.size(); index != 0;) {
        auto& node = data.nodes[--index];
        if (node.operation == Operation::invoke) {
            const auto schema = findSlot(data.actions, node.action, work);
            if (!schema)
                return work.exhausted() ? DecisionStatus::workLimit : DecisionStatus::invalidInput;
            if (!accepts(data.actions[*schema].input, node.input))
                return DecisionStatus::invalidInput;
            node.schema = *schema;
            node.leaves = 1;
        }
        if (index != 0)
            data.nodes[node.parent].leaves += node.leaves;
    }
    return compileClaims(data, work);
}
}

MissionActionPlan::MissionActionPlan(std::shared_ptr<const ActionPlanStorage> data) noexcept
    : data_(std::move(data)) {}

MissionActionBuilder::MissionActionBuilder(MissionActionPlanLimits limits, WorkContext& context)
    : limits_(limits), work_(context.work) {
    if (charge())
        status_ = allocateSetup(limits_.maximumBytes, context.memory, memory_, data_);
}

bool MissionActionBuilder::enter() noexcept {
    if ((busy_ || sealed_) && status_ == DecisionStatus::ready)
        status_ = DecisionStatus::invalidInput;
    return status_ == DecisionStatus::ready;
}

bool MissionActionBuilder::charge(std::size_t amount) noexcept {
    if (!work_.consume(amount))
        status_ = DecisionStatus::workLimit;
    return status_ == DecisionStatus::ready;
}

MissionActionBuilder&
MissionActionBuilder::action(const MissionActionDefinition& definition) noexcept {
    if (!enter())
        return *this;
    auto& claims = data_->claims;
    if (!validKind(definition.input) || !validKind(definition.output))
        status_ = DecisionStatus::invalidInput;
    else if (data_->actions.size() == limits_.maximumActions
             || definition.resources.size() > limits_.maximumClaims - claims.size())
        status_ = DecisionStatus::nodeLimit;
    if (status_ != DecisionStatus::ready || !charge() || !charge(definition.resources.size()))
        return *this;
    busy_ = true;
    LeaveSetup leave{busy_};
    try {
        const auto start = claims.size();
        for (const auto resource : definition.resources)
            claims.push_back({resource});
        data_->actions.push_back({definition.id,
                                  definition.input,
                                  definition.output,
                                  start,
                                  claims.size(),
                                  definition.resumable});
    } catch (const std::bad_alloc&) {
        if (status_ == DecisionStatus::ready)
            status_ = allocationStatus(memory_.get());
    } catch (...) {
        if (status_ == DecisionStatus::ready)
            status_ = DecisionStatus::callbackFailure;
    }
    return *this;
}

MissionActionBuilder& MissionActionBuilder::append(Operation operation,
                                                   MissionActionId action,
                                                   MissionValue input) noexcept {
    if (!enter())
        return *this;
    auto& nodes = data_->nodes;
    const auto index = nodes.size();
    if (!parent_ && index != 0)
        status_ = DecisionStatus::invalidInput;
    else if (index == limits_.maximumNodes)
        status_ = DecisionStatus::nodeLimit;
    else if (depth_ >= limits_.maximumDepth)
        status_ = DecisionStatus::depthLimit;
    if (status_ != DecisionStatus::ready || !charge())
        return *this;
    busy_ = true;
    LeaveSetup leave{busy_};
    try {
        const auto leaf = operation == Operation::invoke;
        nodes.push_back({operation, parent_.value_or(index), leaf ? index + 1 : 0, action, input});
        if (!leaf) {
            parent_ = index;
            ++depth_;
        }
    } catch (const std::bad_alloc&) {
        if (status_ == DecisionStatus::ready)
            status_ = allocationStatus(memory_.get());
    } catch (...) {
        if (status_ == DecisionStatus::ready)
            status_ = DecisionStatus::callbackFailure;
    }
    return *this;
}

MissionActionBuilder& MissionActionBuilder::sequence() noexcept {
    return append(Operation::sequence, {}, {});
}
MissionActionBuilder& MissionActionBuilder::parallel() noexcept {
    return append(Operation::parallel, {}, {});
}
MissionActionBuilder& MissionActionBuilder::invoke(MissionActionId id,
                                                   MissionValue value) noexcept {
    return append(Operation::invoke, id, value);
}

MissionActionBuilder& MissionActionBuilder::end() noexcept {
    if (!enter())
        return *this;
    if (!parent_) {
        status_ = DecisionStatus::invalidInput;
        return *this;
    }
    if (charge()) {
        const auto index = *parent_;
        auto& node = data_->nodes[index];
        node.end = data_->nodes.size();
        parent_ = node.parent == index ? std::nullopt : std::optional{node.parent};
        --depth_;
    }
    return *this;
}

MissionActionBuild MissionActionBuilder::build() noexcept {
    if (!enter())
        return {status_, {}};
    sealed_ = true;
    if (parent_ || data_->nodes.empty())
        return {status_ = DecisionStatus::invalidInput, {}};
    try {
        const auto compiled = compilePlan(*data_, limits_.maximumDepth, work_);
        if (status_ == DecisionStatus::ready)
            status_ = compiled;
    } catch (const QuotaResource::LimitExceeded&) {
        if (status_ == DecisionStatus::ready)
            status_ = DecisionStatus::memoryLimit;
    } catch (const std::bad_alloc&) {
        if (status_ == DecisionStatus::ready)
            status_ = allocationStatus(memory_.get());
    } catch (...) {
        if (status_ == DecisionStatus::ready)
            status_ = DecisionStatus::callbackFailure;
    }
    if (status_ != DecisionStatus::ready)
        return {status_, {}};
    return {status_, MissionActionPlan(std::move(data_))};
}
}
