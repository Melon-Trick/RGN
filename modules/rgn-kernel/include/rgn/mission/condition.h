// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/support/work_context.h>
#include <memory>
#include <optional>

namespace rgn {
class QuotaResource;
namespace mission_detail {
struct ConditionStorage;
class ConditionEvaluator;
}

enum class DecisionStatus {
    ready,
    waitingForObservation,
    invalidInput,
    refused,
    nodeLimit,
    depthLimit,
    branchLimit,
    workLimit,
    memoryLimit,
    allocationFailure,
    callbackFailure
};

enum class ConditionTruth {
    falseValue,
    trueValue,
    unknown
};

struct PredicateId {
    std::uint64_t value;
    friend bool operator==(PredicateId, PredicateId) = default;
};

struct ConditionReading {
    DecisionStatus status;
    std::optional<ConditionTruth> truth;
};

// Synchronous read from a stable observation snapshot. A missing or stale
// observation can report ready/unknown. Temporary allocations and work use
// this context. The source retains neither its scratch nor the context.
class ConditionSource {
public:
    virtual ~ConditionSource() = default;
    virtual ConditionReading read(PredicateId, WorkContext&) = 0;
};

struct ConditionLimits {
    // The quota controller itself uses the parent resource.
    std::size_t maximumNodes, maximumDepth, maximumBytes;
};

struct DecisionEvaluationLimits {
    std::size_t maximumScratchBytes;
};

struct DecisionStatistics {
    std::uint64_t work;
    std::size_t peakScratchBytes;
};

struct ConditionEvaluation {
    ConditionReading result;
    DecisionStatistics statistics;
};

// Immutable and shareable. The setup upstream outlives all copies. Conditions
// hold predicate identities and contain no snapshot or per-instance state.
class Condition {
public:
    [[nodiscard]] ConditionEvaluation
    evaluate(ConditionSource&, WorkContext&, DecisionEvaluationLimits) const noexcept;

private:
    friend class ConditionBuilder;
    friend class DecisionBuilder;
    friend class StateMachineBuilder;
    friend class mission_detail::ConditionEvaluator;
    explicit Condition(std::shared_ptr<const mission_detail::ConditionStorage>) noexcept;
    std::shared_ptr<const mission_detail::ConditionStorage> data_;
};

struct ConditionBuild {
    DecisionStatus status;
    std::optional<Condition> condition;
};

// One preorder tree. all/any/exactlyOne take at least two children,
// exclusiveOr takes two and negate takes one. End each opened operator.
class ConditionBuilder {
public:
    ConditionBuilder(ConditionLimits, WorkBudget&, std::pmr::memory_resource&);
    ConditionBuilder(const ConditionBuilder&) = delete;
    ConditionBuilder& operator=(const ConditionBuilder&) = delete;
    ConditionBuilder& all();
    ConditionBuilder& any();
    ConditionBuilder& negate();
    ConditionBuilder& exclusiveOr();
    ConditionBuilder& exactlyOne();
    ConditionBuilder& test(PredicateId);
    ConditionBuilder& end() noexcept;
    [[nodiscard]] ConditionBuild build() noexcept;

private:
    enum class Operator {
        predicate,
        all,
        any,
        negate,
        exclusiveOr,
        exactlyOne
    };
    friend struct mission_detail::ConditionStorage;
    friend class mission_detail::ConditionEvaluator;
    ConditionBuilder& append(Operator, PredicateId);
    bool enter() noexcept;
    bool charge(std::size_t = 1) noexcept;
    ConditionLimits limits_;
    WorkBudget& work_;
    std::shared_ptr<QuotaResource> memory_;
    std::shared_ptr<mission_detail::ConditionStorage> data_;
    std::optional<std::size_t> parent_;
    std::size_t depth_{};
    DecisionStatus status_{DecisionStatus::ready};
    bool busy_{}, sealed_{};
};
}
