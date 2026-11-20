// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/condition_storage.h"
#include "../detail/decision_storage.h"
#include <rgn/support/quota_resource.h>

namespace rgn::mission_detail {
namespace {
using Operator = ConditionStorage::Operator;
using enum ConditionTruth;

struct Frame {
    std::size_t index;
    bool sawTrue{}, sawUnknown{};

    std::optional<ConditionTruth> accept(Operator operation, ConditionTruth value) noexcept {
        switch (operation) {
            case Operator::negate:
                if (value == unknown)
                    return unknown;
                return value == trueValue ? falseValue : trueValue;
            case Operator::all:
                if (value == falseValue)
                    return falseValue;
                break;
            case Operator::any:
                if (value == trueValue)
                    return trueValue;
                break;
            case Operator::exclusiveOr:
                if (value == unknown)
                    return unknown;
                [[fallthrough]];
            case Operator::exactlyOne:
                if (value == trueValue && sawTrue)
                    return falseValue;
                break;
            case Operator::predicate:
                break;
        }
        sawTrue = sawTrue || value == trueValue;
        sawUnknown = sawUnknown || value == unknown;
        return {};
    }

    ConditionTruth finish(Operator operation) const noexcept {
        if (sawUnknown)
            return unknown;
        return operation == Operator::all || sawTrue ? trueValue : falseValue;
    }
};

bool validReading(const ConditionReading& reading) noexcept {
    switch (reading.status) {
        case DecisionStatus::ready:
            return reading.truth == falseValue || reading.truth == trueValue
                   || reading.truth == unknown;
        case DecisionStatus::invalidInput:
        case DecisionStatus::refused:
        case DecisionStatus::workLimit:
        case DecisionStatus::memoryLimit:
        case DecisionStatus::allocationFailure:
        case DecisionStatus::callbackFailure:
            return !reading.truth;
        default:
            return false;
    }
}
}

class ConditionEvaluator {
public:
    ConditionEvaluator(ConditionSource& source,
                       WorkContext& context,
                       DecisionEvaluationLimits limits) noexcept
        : source_(source), scratch_(limits.maximumScratchBytes, context.memory),
          context_{context.work, scratch_}, stack_(&scratch_), startWork_(context.work.used()) {}

    [[nodiscard]] DecisionStatistics statistics() const noexcept {
        return {context_.work.used() - startWork_, scratch_.peak()};
    }

    bool charge() noexcept {
        return context_.work.consume(1);
    }

    ConditionReading evaluate(const Condition& condition) noexcept {
        const auto data = condition.data_;
        if (!data)
            return {DecisionStatus::invalidInput, {}};
        stack_.clear();
        try {
            return traverse(*data);
        } catch (const QuotaResource::LimitExceeded&) {
            return {failure(DecisionStatus::memoryLimit), {}};
        } catch (const std::bad_alloc&) {
            return {failure(DecisionStatus::allocationFailure), {}};
        } catch (...) {
            return {failure(DecisionStatus::callbackFailure), {}};
        }
    }

private:
    DecisionStatus failure(DecisionStatus fallback) const noexcept {
        if (context_.work.exhausted())
            return DecisionStatus::workLimit;
        if (scratch_.exhausted())
            return DecisionStatus::memoryLimit;
        if (scratch_.allocationFailed() && fallback != DecisionStatus::memoryLimit)
            return DecisionStatus::allocationFailure;
        return fallback;
    }

    ConditionReading traverse(const ConditionStorage& storage) {
        const auto& nodes = storage.nodes;
        std::size_t index{};
        // V visited nodes, D maximum visited depth: O(V) amortized time
        // and O(D) scratch, excluding source reads and allocations. Skip an
        // entire unused subtree by index. Reuse the stack across all guards
        // of a decision; shallow trees pay only for their visited depth.
        for (;;) {
            if (!charge())
                return {DecisionStatus::workLimit, {}};
            const auto& node = nodes[index];
            if (node.operation != Operator::predicate) {
                stack_.push_back({index});
                ++index;
                continue;
            }
            const auto read = source_.read(node.predicate, context_);
            if (const auto status = failure(DecisionStatus::ready); status != DecisionStatus::ready)
                return {status, {}};
            if (!validReading(read))
                return {DecisionStatus::invalidInput, {}};
            if (read.status != DecisionStatus::ready)
                return read;

            auto value = *read.truth;
            auto next = node.end;
            while (!stack_.empty()) {
                auto& frame = stack_.back();
                const auto& parent = nodes[frame.index];
                const auto decisive = frame.accept(parent.operation, value);
                if (!decisive && next < parent.end) {
                    index = next;
                    break;
                }
                value = decisive.value_or(frame.finish(parent.operation));
                next = parent.end;
                stack_.pop_back();
            }
            if (stack_.empty())
                return {DecisionStatus::ready, value};
        }
    }

    ConditionSource& source_;
    QuotaResource scratch_;
    WorkContext context_;
    std::pmr::vector<Frame> stack_;
    std::uint64_t startWork_;
};
}

namespace rgn {
ConditionEvaluation Condition::evaluate(ConditionSource& source,
                                        WorkContext& context,
                                        DecisionEvaluationLimits limits) const noexcept {
    mission_detail::ConditionEvaluator evaluation(source, context, limits);
    const auto reading = evaluation.evaluate(*this);
    return {reading, evaluation.statistics()};
}

DecisionSelection Decision::select(ConditionSource& source,
                                   WorkContext& context,
                                   DecisionEvaluationLimits limits) const noexcept {
    mission_detail::ConditionEvaluator evaluation(source, context, limits);
    const auto data = data_;
    if (!data)
        return {DecisionStatus::invalidInput, {}, {}, evaluation.statistics()};
    for (std::size_t index = 0; index < data->cases.size(); ++index) {
        if (!evaluation.charge())
            return {DecisionStatus::workLimit, {}, index, evaluation.statistics()};
        const auto& entry = data->cases[index];
        const auto result = evaluation.evaluate(entry.condition);
        if (result.status != DecisionStatus::ready)
            return {result.status, {}, index, evaluation.statistics()};
        if (result.truth == ConditionTruth::trueValue)
            return {DecisionStatus::ready, entry.branch, index, evaluation.statistics()};
        if (result.truth == ConditionTruth::unknown)
            return {data->unknown ? DecisionStatus::ready : DecisionStatus::waitingForObservation,
                    data->unknown,
                    index,
                    evaluation.statistics()};
    }
    return {DecisionStatus::ready, data->fallback, {}, evaluation.statistics()};
}
}
