// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/decision.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <memory_resource>
#include <span>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
using enum ConditionTruth;
constexpr ConditionLimits conditionLimits{256, 64, 65536};
constexpr DecisionLimits decisionLimits{8, 65536};
constexpr DecisionEvaluationLimits evaluationLimits{4096};

void require(bool passed, const char* message) {
    if (!passed)
        throw std::runtime_error(message);
}

struct Observation final : ConditionSource {
    std::array<ConditionTruth, 8> facts{};
    std::array<PredicateId, 16> calls{};
    std::size_t count{};
    DecisionStatus refusal{DecisionStatus::ready};
    bool exhaustWork{}, exhaustScratch{}, throwRead{};
    ConditionReading read(PredicateId predicate, WorkContext& context) override {
        require(predicate.value < facts.size() && count < calls.size(), "unexpected predicate");
        calls[count++] = predicate;
        if (exhaustWork)
            static_cast<void>(context.work.consume(context.work.limit()));
        if (exhaustScratch) {
            try {
                auto* memory = context.memory.allocate(evaluationLimits.maximumScratchBytes + 1);
                context.memory.deallocate(memory, evaluationLimits.maximumScratchBytes + 1);
            } catch (const std::bad_alloc&) {}
        }
        if (throwRead)
            throw std::runtime_error("host observation failure");
        return {refusal,
                refusal == DecisionStatus::ready ? std::optional{facts[predicate.value]}
                                                 : std::nullopt};
    }
};

ConditionEvaluation evaluate(const Condition& condition,
                             Observation& observation,
                             std::uint64_t credits = 256,
                             DecisionEvaluationLimits limits = evaluationLimits) {
    WorkBudget work(credits);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    observation.count = 0;
    return condition.evaluate(observation, context, limits);
}

DecisionSelection select(const Decision& decision,
                         Observation& observation,
                         std::uint64_t credits = 256,
                         DecisionEvaluationLimits limits = evaluationLimits) {
    WorkBudget work(credits);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    observation.count = 0;
    return decision.select(observation, context, limits);
}

struct Setup {
    std::pmr::memory_resource& memory = *std::pmr::new_delete_resource();
    WorkBudget work{4096};
    Condition leaf(PredicateId predicate) {
        return ConditionBuilder(conditionLimits, work, memory)
            .test(predicate)
            .build()
            .condition.value();
    }
};

void truthTables() {
    Setup setup;
    const auto& limits = conditionLimits;
    auto& work = setup.work;
    auto& memory = setup.memory;
    const auto conjunction = ConditionBuilder(limits, work, memory)
                                 .all()
                                 .test({0})
                                 .test({1})
                                 .end()
                                 .build()
                                 .condition.value();
    const auto disjunction = ConditionBuilder(limits, work, memory)
                                 .any()
                                 .test({0})
                                 .test({1})
                                 .end()
                                 .build()
                                 .condition.value();
    const auto negation =
        ConditionBuilder(limits, work, memory).negate().test({0}).end().build().condition.value();
    const auto exclusive = ConditionBuilder(limits, work, memory)
                               .exclusiveOr()
                               .test({0})
                               .test({1})
                               .end()
                               .build()
                               .condition.value();
    const auto countOne = ConditionBuilder(limits, work, memory)
                              .exactlyOne()
                              .test({0})
                              .test({1})
                              .test({2})
                              .end()
                              .build()
                              .condition.value();
    constexpr std::array values{falseValue, trueValue, unknown};
    constexpr ConditionTruth andTable[3][3]{{falseValue, falseValue, falseValue},
                                            {falseValue, trueValue, unknown},
                                            {falseValue, unknown, unknown}};
    constexpr ConditionTruth orTable[3][3]{{falseValue, trueValue, unknown},
                                           {trueValue, trueValue, trueValue},
                                           {unknown, trueValue, unknown}};
    constexpr ConditionTruth xorTable[3][3]{{falseValue, trueValue, unknown},
                                            {trueValue, falseValue, unknown},
                                            {unknown, unknown, unknown}};
    constexpr std::array notTable{trueValue, falseValue, unknown};
    Observation source;
    for (std::size_t left = 0; left < values.size(); ++left) {
        source.facts[0] = values[left];
        require(evaluate(negation, source).result.truth == notTable[left], "NOT table");
        for (std::size_t right = 0; right < values.size(); ++right) {
            source.facts[1] = values[right];
            require(evaluate(conjunction, source).result.truth == andTable[left][right],
                    "AND table");
            require(evaluate(disjunction, source).result.truth == orTable[left][right], "OR table");
            require(evaluate(exclusive, source).result.truth == xorTable[left][right], "XOR table");
            for (const auto last : values) {
                source.facts[2] = last;
                const std::array operands{values[left], values[right], last};
                std::size_t knownTrue{}, unresolved{};
                for (const auto operand : operands) {
                    knownTrue += operand == trueValue;
                    unresolved += operand == unknown;
                }
                const auto expected = knownTrue > 1 ? falseValue
                                      : unresolved  ? unknown
                                      : knownTrue   ? trueValue
                                                    : falseValue;
                require(evaluate(countOne, source).result.truth == expected, "exactly one table");
            }
        }
    }
}

void order() {
    Setup setup;
    const auto condition = ConditionBuilder(conditionLimits, setup.work, setup.memory)
                               .all()
                               .test({0})
                               .any()
                               .test({1})
                               .test({2})
                               .test({3})
                               .end()
                               .negate()
                               .test({4})
                               .end()
                               .end()
                               .build()
                               .condition.value();
    Observation source;
    source.facts = {trueValue, unknown, trueValue, unknown, falseValue};
    const auto result = evaluate(condition, source, 7);
    require(result.result.truth == trueValue && result.statistics.work == 7,
            "scoped unknown and short circuit preserve an exact work boundary");
    const std::array expected{PredicateId{0}, PredicateId{1}, PredicateId{2}, PredicateId{4}};
    require(source.count == expected.size()
                && std::equal(expected.begin(), expected.end(), source.calls.begin()),
            "the skipped subtree reads no observation");
    source.facts[0] = falseValue;
    const auto skipped = evaluate(condition, source, 2);
    require(skipped.result.truth == falseValue && source.count == 1,
            "false skips the entire suffix of AND");
    const auto exclusive = ConditionBuilder(conditionLimits, setup.work, setup.memory)
                               .exclusiveOr()
                               .test({1})
                               .test({2})
                               .end()
                               .build()
                               .condition.value();
    const auto unresolved = evaluate(exclusive, source, 2);
    require(unresolved.result.truth == unknown && source.count == 1,
            "unknown XOR has a determined unknown result without another read");
}

void branches() {
    Setup setup;
    const auto first = setup.leaf({0});
    const auto second = setup.leaf({1});
    const auto decision = DecisionBuilder(decisionLimits, setup.work, setup.memory)
                              .ifThen(first, {11})
                              .elseIf(second, {22})
                              .otherwise({33})
                              .onUnknown({44})
                              .build()
                              .decision.value();
    Observation source;
    source.facts = {trueValue, trueValue};
    auto result = select(decision, source);
    require(result.branch == DecisionBranch{11} && result.guard == 0 && source.count == 1,
            "first true guard wins");
    source.facts[0] = falseValue;
    result = select(decision, source);
    require(result.branch == DecisionBranch{22} && result.guard == 1 && source.count == 2,
            "ELSE IF wins after a false guard");
    source.facts[1] = falseValue;
    result = select(decision, source);
    require(result.branch == DecisionBranch{33} && !result.guard && source.count == 2,
            "ELSE requires all guards to be false");
    source.facts = {unknown, trueValue};
    result = select(decision, source);
    require(result.status == DecisionStatus::ready && result.branch == DecisionBranch{44}
                && result.guard == 0 && source.count == 1,
            "an unknown higher-priority guard selects the explicit unknown outcome");
    const auto waiting = DecisionBuilder(decisionLimits, setup.work, setup.memory)
                             .ifThen(first, {11})
                             .elseIf(second, {22})
                             .otherwise({33})
                             .build()
                             .decision.value();
    result = select(waiting, source);
    require(result.status == DecisionStatus::waitingForObservation && !result.branch
                && result.guard == 0 && source.count == 1,
            "an unhandled unknown returns a wait");
    source.refusal = DecisionStatus::refused;
    result = select(decision, source);
    require(result.status == DecisionStatus::refused && !result.branch && source.count == 1,
            "a refusal is preserved without choosing a later branch");
}

void validity() {
    Setup setup;
    auto& work = setup.work;
    auto& memory = setup.memory;
    auto bad =
        ConditionBuilder(conditionLimits, work, memory).negate().test({0}).test({1}).end().build();
    require(bad.status == DecisionStatus::invalidInput && !bad.condition, "unary arity");
    bad = ConditionBuilder(conditionLimits, work, memory).exclusiveOr().test({0}).end().build();
    require(bad.status == DecisionStatus::invalidInput && !bad.condition, "binary XOR arity");
    bad = ConditionBuilder(conditionLimits, work, memory).all().test({0}).test({1}).build();
    require(bad.status == DecisionStatus::invalidInput && !bad.condition, "unclosed operator");
    bad = ConditionBuilder(conditionLimits, work, memory).test({0}).test({1}).build();
    require(bad.status == DecisionStatus::invalidInput && !bad.condition, "multiple roots");
    auto first = setup.leaf({0});
    auto retained = std::move(first);
    require(DecisionBuilder(decisionLimits, work, memory)
                    .ifThen(first, {1})
                    .otherwise({2})
                    .build()
                    .status
                == DecisionStatus::invalidInput,
            "moved definition cannot be published");
    const auto misplaced =
        DecisionBuilder(decisionLimits, work, memory).elseIf(retained, {1}).otherwise({2}).build();
    const auto missing =
        DecisionBuilder(decisionLimits, work, memory).ifThen(retained, {1}).build();
    require(!misplaced.decision && !missing.decision, "decision shape is validated at setup");
    Observation source;
    source.facts[0] = static_cast<ConditionTruth>(-1);
    require(evaluate(retained, source).result.status == DecisionStatus::invalidInput,
            "invalid observation discriminant");
    source.throwRead = true;
    require(evaluate(retained, source).result.status == DecisionStatus::callbackFailure,
            "host error is distinct from an unknown observation");
}

void resources() {
    Setup setup;
    auto& work = setup.work;
    auto& memory = setup.memory;
    const auto condition = ConditionBuilder(conditionLimits, work, memory)
                               .all()
                               .test({0})
                               .test({1})
                               .end()
                               .build()
                               .condition.value();
    const auto decision = DecisionBuilder(decisionLimits, work, memory)
                              .ifThen(condition, {1})
                              .otherwise({2})
                              .build()
                              .decision.value();
    Observation source;
    source.facts = {trueValue, trueValue};
    auto result = select(decision, source, 2);
    require(result.status == DecisionStatus::workLimit && !result.branch && source.count == 0,
            "work exhaustion occurs before a predicate read and publishes no branch");
    result = select(decision, source, 10, {0});
    require(result.status == DecisionStatus::memoryLimit && !result.branch && source.count == 0,
            "stack cap refuses before observation");
    result = select(decision, source, 4);
    require(result.branch == DecisionBranch{1} && result.statistics.peakScratchBytes > 0,
            "exact work and bounded scratch suffice");
    const auto leaf = setup.leaf({0});
    const auto direct = evaluate(leaf, source, 1, {0});
    require(direct.result.status == DecisionStatus::ready && direct.result.truth == trueValue
                && direct.statistics.peakScratchBytes == 0,
            "a leaf needs no traversal storage");
    source.exhaustWork = true;
    require(evaluate(leaf, source).result.status == DecisionStatus::workLimit,
            "a callback cannot publish success after work refusal");
    source.exhaustWork = false;
    source.exhaustScratch = true;
    require(evaluate(leaf, source).result.status == DecisionStatus::memoryLimit,
            "a callback cannot publish success after catching memory refusal");
    const auto depth =
        ConditionBuilder({3, 1, 65536}, work, memory).negate().test({0}).end().build();
    const auto nodes =
        ConditionBuilder({1, 4, 65536}, work, memory).negate().test({0}).end().build();
    const auto bytes = ConditionBuilder({2, 2, 0}, work, memory).test({0}).build();
    const auto branches =
        DecisionBuilder({1, 65536}, work, memory).ifThen(leaf, {1}).otherwise({2}).build();
    require(depth.status == DecisionStatus::depthLimit && nodes.status == DecisionStatus::nodeLimit
                && bytes.status == DecisionStatus::memoryLimit
                && branches.status == DecisionStatus::branchLimit,
            "setup caps are reported separately");
}
}

int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    const std::string_view category(argv[1]);
    try {
        if (category == "truth")
            truthTables();
        else if (category == "order")
            order();
        else if (category == "branches")
            branches();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else
            return 2;
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
