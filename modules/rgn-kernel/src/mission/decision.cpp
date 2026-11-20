// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/decision.h>
#include "detail/decision_storage.h"
#include "detail/setup.h"

namespace rgn {
using mission_detail::DecisionStorage;
using mission_detail::LeaveSetup;

Decision::Decision(std::shared_ptr<const DecisionStorage> data) noexcept : data_(std::move(data)) {}

DecisionBuilder::DecisionBuilder(DecisionLimits limits,
                                 WorkBudget& work,
                                 std::pmr::memory_resource& upstream)
    : limits_(limits), work_(work) {
    if (!work_.consume(1))
        status_ = DecisionStatus::workLimit;
    else
        status_ = mission_detail::allocateSetup(limits_.maximumBytes, upstream, memory_, data_);
}

bool DecisionBuilder::enter() noexcept {
    if ((sealed_ || busy_) && status_ == DecisionStatus::ready)
        status_ = DecisionStatus::invalidInput;
    return status_ == DecisionStatus::ready;
}

bool DecisionBuilder::chargeBranch() noexcept {
    if (branches_ >= limits_.maximumBranches)
        status_ = DecisionStatus::branchLimit;
    else if (!work_.consume(1))
        status_ = DecisionStatus::workLimit;
    else
        ++branches_;
    return status_ == DecisionStatus::ready;
}

DecisionBuilder&
DecisionBuilder::append(const Condition& condition, DecisionBranch branch, bool first) {
    if (!enter())
        return *this;
    if (!condition.data_ || data_->fallback || first != data_->cases.empty()) {
        status_ = DecisionStatus::invalidInput;
        return *this;
    }
    if (!chargeBranch())
        return *this;
    busy_ = true;
    LeaveSetup leave{busy_};
    try {
        // C cases: O(C) amortized setup and retained records. Conditions are
        // shared, with no repetition of their graphs in the decision table.
        data_->cases.push_back({condition, branch});
    } catch (const std::bad_alloc&) {
        if (status_ == DecisionStatus::ready)
            status_ = mission_detail::allocationStatus(memory_.get());
    } catch (...) {
        if (status_ == DecisionStatus::ready)
            status_ = DecisionStatus::callbackFailure;
    }
    return *this;
}

DecisionBuilder& DecisionBuilder::finish(DecisionBranch branch, bool unknown) noexcept {
    if (!enter())
        return *this;
    auto& outcome = unknown ? data_->unknown : data_->fallback;
    if (outcome || data_->cases.empty())
        status_ = DecisionStatus::invalidInput;
    else if (chargeBranch())
        outcome = branch;
    return *this;
}

DecisionBuilder& DecisionBuilder::ifThen(const Condition& condition, DecisionBranch branch) {
    return append(condition, branch, true);
}
DecisionBuilder& DecisionBuilder::elseIf(const Condition& condition, DecisionBranch branch) {
    return append(condition, branch, false);
}
DecisionBuilder& DecisionBuilder::otherwise(DecisionBranch branch) {
    return finish(branch, false);
}
DecisionBuilder& DecisionBuilder::onUnknown(DecisionBranch branch) {
    return finish(branch, true);
}

DecisionBuild DecisionBuilder::build() noexcept {
    if (!enter())
        return {status_, {}};
    sealed_ = true;
    if (data_->cases.empty() || !data_->fallback)
        return {status_ = DecisionStatus::invalidInput, {}};
    if (!work_.consume(1))
        return {status_ = DecisionStatus::workLimit, {}};
    return {DecisionStatus::ready, Decision(std::move(data_))};
}
}
