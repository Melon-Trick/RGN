// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering_guard.h>
#include <rgn/support/quota_resource.h>
#include "detail/guard_validation.h"
#include "../../support/shared_resource_allocator.h"

namespace rgn {
namespace steering_detail {
struct GuardStorage {
    explicit GuardStorage(std::pmr::memory_resource& memory) : nodes(&memory) {}
    std::pmr::vector<SteeringGuardNode> nodes;
    SteeringGuardLimits limits{};
    SteeringGuardStatistics statistics{};
};
}
namespace {
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
}
SteeringGuards::SteeringGuards(std::shared_ptr<const steering_detail::GuardStorage> data)
    : data_(std::move(data)) {}
SteeringGuardProgram SteeringGuards::view() const& noexcept {
    return data_ ? SteeringGuardProgram{data_->nodes,
                                        data_->limits.maximumNodes,
                                        data_->limits.maximumDepth}
                 : SteeringGuardProgram{};
}
std::size_t SteeringGuards::conditions() const noexcept {
    return data_ ? data_->statistics.conditions : 0;
}
SteeringGuardStatistics SteeringGuards::statistics() const noexcept {
    return data_ ? data_->statistics : SteeringGuardStatistics{};
}
bool SteeringGuardBuilder::charge(std::size_t count) noexcept {
    if (!work_.consume(count)) {
        status_ = SteeringStatus::workLimit;
        return false;
    }
    used_ += count;
    return true;
}
void SteeringGuardBuilder::allocationFailure() noexcept {
    if (status_ == SteeringStatus::ready)
        status_ = memory_ && memory_->exhausted() ? SteeringStatus::memoryLimit
                                                  : SteeringStatus::allocationFailure;
}
SteeringGuardBuilder::SteeringGuardBuilder(SteeringGuardLimits limits,
                                           WorkBudget& work,
                                           std::pmr::memory_resource& upstream) noexcept
    : limits_(limits), work_(work) {
    if (!charge())
        return;
    try {
        memory_ = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        data_ = std::allocate_shared<steering_detail::GuardStorage>(
            detail::SharedResourceAllocator<steering_detail::GuardStorage>(memory_), *memory_);
    } catch (const std::bad_alloc&) {
        allocationFailure();
    } catch (...) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::callbackFailure;
    }
}
bool SteeringGuardBuilder::enter() noexcept {
    if (sealed_ || busy_) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::invalidInput;
        return false;
    }
    if (status_ != SteeringStatus::ready)
        return false;
    busy_ = true;
    return true;
}
SteeringGuardBuilder& SteeringGuardBuilder::append(SteeringGuardKind kind,
                                                   SteeringCondition condition) noexcept {
    if (!enter())
        return *this;
    Leave leave{busy_};
    if (data_->nodes.size() >= limits_.maximumNodes || depth_ >= limits_.maximumDepth
        || (!parent_ && conditions_ >= limits_.maximumConditions)) {
        status_ = SteeringStatus::termLimit;
        return *this;
    }
    if (kind == SteeringGuardKind::predicate && !steering_detail::validGuardCondition(condition)) {
        status_ = SteeringStatus::invalidInput;
        return *this;
    }
    if (!charge())
        return *this;
    try {
        const auto index = data_->nodes.size();
        // N appended records: amortized O(N) time and O(N) retained storage,
        // no AST, recursive traversal or copy of a prefix per expression.
        // Vector growth's old+new requested bytes share the one quota. Upstream
        // allocation/refcount work is excluded. Publication never copies nodes.
        data_->nodes.push_back({kind,
                                parent_.value_or(index),
                                kind == SteeringGuardKind::predicate ? index + 1 : 0,
                                condition});
        if (!parent_)
            ++conditions_;
        if (kind != SteeringGuardKind::predicate) {
            parent_ = index;
            ++depth_;
        }
    } catch (const std::bad_alloc&) {
        allocationFailure();
    } catch (...) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::callbackFailure;
    }
    return *this;
}
SteeringGuardBuilder& SteeringGuardBuilder::all() noexcept {
    return append(SteeringGuardKind::all);
}
SteeringGuardBuilder& SteeringGuardBuilder::any() noexcept {
    return append(SteeringGuardKind::any);
}
SteeringGuardBuilder& SteeringGuardBuilder::negate() noexcept {
    return append(SteeringGuardKind::negate);
}
SteeringGuardBuilder& SteeringGuardBuilder::test(SteeringCondition value) noexcept {
    return append(SteeringGuardKind::predicate, value);
}
SteeringGuardBuilder& SteeringGuardBuilder::forest(std::span<const SteeringGuardNode> nodes,
                                                   std::size_t conditions) noexcept {
    if (!enter())
        return *this;
    Leave leave{busy_};
    if (!data_->nodes.empty() || parent_ || conditions_) {
        status_ = SteeringStatus::invalidInput;
        return *this;
    }
    if (nodes.size() > limits_.maximumNodes || conditions > limits_.maximumConditions) {
        status_ = SteeringStatus::termLimit;
        return *this;
    }
    if (!charge() || !charge(nodes.size()))
        return *this;
    try {
        // N records: O(N) charged copy, O(N) retained bytes under the same quota.
        // No borrowed node/recursive AST survives; terminal validation is shared
        // with fluent construction. Allocator/refcount costs are additional.
        if (!nodes.empty())
            data_->nodes.assign(nodes.begin(), nodes.end());
        conditions_ = conditions;
    } catch (const std::bad_alloc&) {
        allocationFailure();
    } catch (...) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::callbackFailure;
    }
    return *this;
}
SteeringGuardBuilder& SteeringGuardBuilder::end() noexcept {
    if (!enter())
        return *this;
    Leave leave{busy_};
    if (!parent_) {
        status_ = SteeringStatus::invalidInput;
        return *this;
    }
    if (!charge())
        return *this;
    auto& node = data_->nodes[*parent_];
    const auto first = *parent_ + 1;
    const auto count = data_->nodes.size();
    bool valid = first < count;
    if (valid) {
        const auto second = data_->nodes[first].end;
        valid = node.kind == SteeringGuardKind::negate
                    ? second == count
                    : second > first && second < count && data_->nodes[second].end == count;
    }
    if (!valid) {
        status_ = SteeringStatus::invalidInput;
        return *this;
    }
    // O(1) per close: children already closed; parent links are construction
    // indices, not pointers into a vector that may grow.
    node.end = count;
    parent_ = node.parent == *parent_ ? std::nullopt : std::optional{node.parent};
    --depth_;
    return *this;
}
SteeringGuardStatistics SteeringGuardBuilder::statistics() const noexcept {
    return {used_,
            data_ ? data_->nodes.size() : 0,
            conditions_,
            memory_ ? memory_->resident() : 0,
            memory_ ? memory_->peak() : 0,
            memory_ ? sizeof(QuotaResource) : 0};
}
SteeringGuardBuild SteeringGuardBuilder::build() noexcept {
    if (busy_ || sealed_) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::invalidInput;
        return {status_, {}, statistics()};
    }
    busy_ = true;
    Leave leave{busy_};
    sealed_ = true;
    if (status_ == SteeringStatus::ready && parent_)
        status_ = SteeringStatus::invalidInput;
    if (status_ == SteeringStatus::ready && charge() && charge(data_->nodes.size())) {
        // Complete validation is shared with runtime selection: O(N) work,
        // O(1) scratch. It includes all roots, even those runtime short circuits.
        status_ = steering_detail::validateGuardForest(
            {data_->nodes, limits_.maximumNodes, limits_.maximumDepth}, conditions_);
    }
    if (status_ != SteeringStatus::ready) {
        data_.reset();
        return {status_, {}, statistics()};
    }
    data_->limits = limits_;
    data_->statistics = statistics();
    auto result = SteeringGuardBuild{status_, SteeringGuards(data_), data_->statistics};
    data_.reset();
    return result;
}
} // namespace rgn
