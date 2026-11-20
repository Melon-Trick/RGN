// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/condition.h>
#include "../support/preorder_forest.h"
#include "detail/condition_storage.h"
#include "detail/setup.h"

namespace rgn {
namespace {
using mission_detail::ConditionStorage;
using mission_detail::LeaveSetup;

bool validArity(std::span<const ConditionStorage::Node> nodes, std::size_t index) noexcept {
    const auto& node = nodes[index];
    auto child = index + 1;
    using enum ConditionStorage::Operator;
    if (node.operation == predicate)
        return node.end == child;
    std::size_t count{};
    // Count only direct children. Across a validated tree each child is
    // counted once, so local checks add O(N) time and O(1) scratch.
    while (child < node.end) {
        const auto end = nodes[child].end;
        if (end <= child || end > node.end)
            return false;
        ++count;
        child = end;
    }
    switch (node.operation) {
        case all:
        case any:
        case exactlyOne:
            return count >= 2;
        case exclusiveOr:
            return count == 2;
        case negate:
            return count == 1;
        default:
            return false;
    }
}
}

Condition::Condition(std::shared_ptr<const ConditionStorage> data) noexcept
    : data_(std::move(data)) {}

ConditionBuilder::ConditionBuilder(ConditionLimits limits,
                                   WorkBudget& work,
                                   std::pmr::memory_resource& upstream)
    : limits_(limits), work_(work) {
    if (charge())
        status_ = mission_detail::allocateSetup(limits_.maximumBytes, upstream, memory_, data_);
}

bool ConditionBuilder::enter() noexcept {
    if ((busy_ || sealed_) && status_ == DecisionStatus::ready)
        status_ = DecisionStatus::invalidInput;
    return status_ == DecisionStatus::ready;
}

bool ConditionBuilder::charge(std::size_t amount) noexcept {
    if (!work_.consume(amount))
        status_ = DecisionStatus::workLimit;
    return status_ == DecisionStatus::ready;
}

ConditionBuilder& ConditionBuilder::append(Operator operation, PredicateId predicate) {
    if (!enter())
        return *this;
    auto& nodes = data_->nodes;
    const auto index = nodes.size();
    if (!parent_ && index)
        status_ = DecisionStatus::invalidInput;
    else if (index >= limits_.maximumNodes)
        status_ = DecisionStatus::nodeLimit;
    else if (depth_ >= limits_.maximumDepth)
        status_ = DecisionStatus::depthLimit;
    if (status_ != DecisionStatus::ready || !charge())
        return *this;
    busy_ = true;
    LeaveSetup leave{busy_};
    const bool leaf = operation == Operator::predicate;
    try {
        // N appends: amortized O(N) setup work and O(N) retained records.
        // Vector growth shares the setup quota; allocator costs are separate.
        nodes.push_back({operation, parent_.value_or(index), leaf ? index + 1 : 0, predicate});
        if (!leaf) {
            parent_ = index;
            ++depth_;
        }
    } catch (const std::bad_alloc&) {
        if (status_ == DecisionStatus::ready)
            status_ = mission_detail::allocationStatus(memory_.get());
    } catch (...) {
        if (status_ == DecisionStatus::ready)
            status_ = DecisionStatus::callbackFailure;
    }
    return *this;
}

ConditionBuilder& ConditionBuilder::all() {
    return append(Operator::all, {});
}
ConditionBuilder& ConditionBuilder::any() {
    return append(Operator::any, {});
}
ConditionBuilder& ConditionBuilder::negate() {
    return append(Operator::negate, {});
}
ConditionBuilder& ConditionBuilder::exclusiveOr() {
    return append(Operator::exclusiveOr, {});
}
ConditionBuilder& ConditionBuilder::exactlyOne() {
    return append(Operator::exactlyOne, {});
}
ConditionBuilder& ConditionBuilder::test(PredicateId predicate) {
    return append(Operator::predicate, predicate);
}

ConditionBuilder& ConditionBuilder::end() noexcept {
    if (!enter())
        return *this;
    if (!parent_) {
        status_ = DecisionStatus::invalidInput;
        return *this;
    }
    if (!charge())
        return *this;
    const auto index = *parent_;
    auto& node = data_->nodes[index];
    node.end = data_->nodes.size();
    parent_ = node.parent == index ? std::nullopt : std::optional{node.parent};
    --depth_;
    return *this;
}

ConditionBuild ConditionBuilder::build() noexcept {
    if (!enter())
        return {status_, {}};
    sealed_ = true;
    if (parent_ || data_->nodes.empty())
        return {status_ = DecisionStatus::invalidInput, {}};
    const std::span<const ConditionStorage::Node> nodes = data_->nodes;
    if (!charge(nodes.size()))
        return {status_, {}};
    const auto validity = detail::validatePreorderForest(
        nodes,
        1,
        limits_.maximumDepth,
        [](const ConditionStorage::Node& node) { return node.operation == Operator::predicate; },
        validArity);
    if (validity != detail::ForestValidity::valid)
        return {status_ = DecisionStatus::invalidInput, {}};
    return {DecisionStatus::ready, Condition(std::move(data_))};
}
}
