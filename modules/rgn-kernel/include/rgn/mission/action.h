// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/state_machine.h>

namespace rgn {
namespace mission_detail {
struct ActionPlanStorage;
struct ActionRunStorage;
struct BoundAction;
}

struct MissionActionId {
    std::uint64_t value;
    friend auto operator<=>(MissionActionId, MissionActionId) = default;
};

struct MissionResourceId {
    std::uint64_t value;
    friend auto operator<=>(MissionResourceId, MissionResourceId) = default;
};

struct MissionActionScope {
    // The caller assigns distinct owner lifetimes and distinct runs per owner.
    std::uint64_t owner, generation;
    friend bool operator==(MissionActionScope, MissionActionScope) = default;
};

struct MissionActionTicket {
    MissionActionScope scope;
    std::uint64_t attempt;
    std::size_t invocation;
    friend bool operator==(MissionActionTicket, MissionActionTicket) = default;
};

struct MissionActionDefinition {
    MissionActionId id;
    MissionValueKind input, output;
    std::span<const MissionResourceId> resources;
    bool resumable{};
};

struct MissionActionPlanLimits {
    std::size_t maximumNodes, maximumDepth, maximumActions, maximumClaims, maximumBytes;
};

struct MissionActionRunLimits {
    std::size_t maximumConcurrent, maximumBytes;
};

enum class MissionActionCommand {
    start,
    stop
};
enum class MissionActionReceiptKind {
    accepted,
    rejected,
    succeeded,
    failed,
    cancelled
};
enum class MissionActionPhase {
    idle,
    running,
    stopping,
    succeeded,
    failed,
    cancelled
};
enum class MissionActionWait {
    none,
    receipt,
    resource,
    concurrency
};

struct MissionActionOrder {
    MissionActionCommand command;
    MissionActionTicket ticket;
    MissionActionId action;
    MissionValue input;
};

struct MissionActionReceipt {
    MissionActionTicket ticket;
    MissionActionReceiptKind kind;
    // A successful receipt carries the declared value, including unit.
    std::optional<MissionValue> value;
};

struct MissionActionPoll {
    DecisionStatus status;
    MissionActionPhase phase;
    MissionActionWait wait;
    std::optional<MissionActionOrder> order;
};

struct MissionActionStatistics {
    std::size_t active, succeeded, residentBytes, peakBytes;
};

// Single-owner interpreter. Orders are values. An emitted attempt keeps
// its claims until a correlated terminal receipt, even during interruption.
class MissionActionRun {
public:
    MissionActionRun(MissionActionRun&&) noexcept = default;
    MissionActionRun& operator=(MissionActionRun&&) = delete;
    [[nodiscard]] MissionActionPoll next(WorkBudget&) noexcept;
    [[nodiscard]] DecisionStatus receive(MissionActionReceipt, WorkBudget&) noexcept;
    [[nodiscard]] DecisionStatus cancel(WorkBudget&) noexcept;
    [[nodiscard]] DecisionStatus resume(WorkBudget&) noexcept;
    [[nodiscard]] MissionActionPhase phase() const noexcept;
    [[nodiscard]] MissionActionStatistics statistics() const noexcept;
    [[nodiscard]] std::optional<MissionValue> result(std::size_t invocation) const noexcept;

private:
    friend class MissionActionPlan;
    explicit MissionActionRun(std::shared_ptr<mission_detail::ActionRunStorage>) noexcept;
    std::shared_ptr<mission_detail::ActionRunStorage> data_;
};

struct MissionActionOpen {
    DecisionStatus status;
    std::optional<MissionActionRun> run;
};

class MissionActionPlan {
public:
    [[nodiscard]] MissionActionOpen
    open(MissionActionScope, MissionActionRunLimits, WorkContext&) const noexcept;

private:
    friend class MissionActionBuilder;
    friend class StateMachineBuilder;
    friend struct mission_detail::BoundAction;
    explicit MissionActionPlan(std::shared_ptr<const mission_detail::ActionPlanStorage>) noexcept;
    std::shared_ptr<const mission_detail::ActionPlanStorage> data_;
};

struct MissionActionBuild {
    DecisionStatus status;
    std::optional<MissionActionPlan> plan;
};

struct MissionActionOutput {
    // Preorder index of an invocation within the immutable plan.
    std::size_t invocation;
    MissionFactId fact;
};

struct MissionActionBinding {
    MissionActionPlan plan;
    MissionActionRunLimits limits;
    // Distinct unit events reserved for terminal action receipts.
    MissionEventId succeeded, failed, cancelled;
    std::span<const MissionActionOutput> outputs;
};

// One tree. Declare each action schema once; it may be invoked many times.
class MissionActionBuilder {
public:
    MissionActionBuilder(MissionActionPlanLimits, WorkContext&);
    MissionActionBuilder(const MissionActionBuilder&) = delete;
    MissionActionBuilder& operator=(const MissionActionBuilder&) = delete;
    MissionActionBuilder& action(const MissionActionDefinition&) noexcept;
    MissionActionBuilder& sequence() noexcept;
    MissionActionBuilder& parallel() noexcept;
    MissionActionBuilder& invoke(MissionActionId, MissionValue = {}) noexcept;
    MissionActionBuilder& end() noexcept;
    [[nodiscard]] bool acceptingDeclarations() const noexcept {
        return status_ == DecisionStatus::ready && !busy_ && !sealed_;
    }
    [[nodiscard]] MissionActionBuild build() noexcept;

private:
    enum class Operation {
        invoke,
        sequence,
        parallel
    };
    friend struct mission_detail::ActionPlanStorage;
    MissionActionBuilder& append(Operation, MissionActionId, MissionValue) noexcept;
    bool enter() noexcept;
    bool charge(std::size_t = 1) noexcept;
    MissionActionPlanLimits limits_;
    WorkBudget& work_;
    std::shared_ptr<QuotaResource> memory_;
    std::shared_ptr<mission_detail::ActionPlanStorage> data_;
    std::optional<std::size_t> parent_;
    std::size_t depth_{};
    DecisionStatus status_{DecisionStatus::ready};
    bool busy_{}, sealed_{};
};
}
