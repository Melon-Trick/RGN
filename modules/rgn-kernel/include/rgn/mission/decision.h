// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/condition.h>

namespace rgn {
namespace mission_detail {
struct DecisionStorage;
}

struct DecisionBranch {
    std::uint64_t value;
    friend bool operator==(DecisionBranch, DecisionBranch) = default;
};

struct DecisionSelection {
    DecisionStatus status;
    std::optional<DecisionBranch> branch;
    // Index of the decisive guard, including an unknown guard, when present.
    std::optional<std::size_t> guard;
    DecisionStatistics statistics;
};

struct DecisionLimits {
    // Includes both outcome branches. Shared condition storage is charged
    // by its own build; the quota controller uses the parent resource.
    std::size_t maximumBranches, maximumBytes;
};

// Owns ordered guards and explicit outcomes. Selection produces an identity
// for the caller under the supplied snapshot and budget.
class Decision {
public:
    [[nodiscard]] DecisionSelection
    select(ConditionSource&, WorkContext&, DecisionEvaluationLimits) const noexcept;

private:
    friend class DecisionBuilder;
    explicit Decision(std::shared_ptr<const mission_detail::DecisionStorage>) noexcept;
    std::shared_ptr<const mission_detail::DecisionStorage> data_;
};

struct DecisionBuild {
    DecisionStatus status;
    std::optional<Decision> decision;
};

// ifThen opens the decision once. elseIf appends guards in declaration order.
// An explicit otherwise closes that list. onUnknown is optional.
class DecisionBuilder {
public:
    DecisionBuilder(DecisionLimits, WorkBudget&, std::pmr::memory_resource&);
    DecisionBuilder(const DecisionBuilder&) = delete;
    DecisionBuilder& operator=(const DecisionBuilder&) = delete;
    DecisionBuilder& ifThen(const Condition&, DecisionBranch);
    DecisionBuilder& elseIf(const Condition&, DecisionBranch);
    DecisionBuilder& otherwise(DecisionBranch);
    DecisionBuilder& onUnknown(DecisionBranch);
    [[nodiscard]] DecisionBuild build() noexcept;

private:
    DecisionBuilder& append(const Condition&, DecisionBranch, bool first);
    DecisionBuilder& finish(DecisionBranch, bool unknown) noexcept;
    bool enter() noexcept;
    bool chargeBranch() noexcept;
    DecisionLimits limits_;
    WorkBudget& work_;
    std::shared_ptr<QuotaResource> memory_;
    std::shared_ptr<mission_detail::DecisionStorage> data_;
    std::size_t branches_{};
    DecisionStatus status_{DecisionStatus::ready};
    bool busy_{}, sealed_{};
};
}
