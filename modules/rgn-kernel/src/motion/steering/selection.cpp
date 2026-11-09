// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include "detail/guard_validation.h"
#include <cmath>

namespace rgn {
namespace {

bool matches(const SteeringCondition& condition, bool supported, double speed) noexcept {
    using enum SteeringSupportCondition;
    return (condition.support == any || (condition.support == present) == supported)
           && (!condition.maximumSpeed || speed <= *condition.maximumSpeed);
}

std::optional<bool> evaluateGuard(std::span<const SteeringGuardNode> nodes,
                                  std::size_t root,
                                  bool supported,
                                  double speed,
                                  WorkBudget& work) noexcept {
    auto index = root;
    using enum SteeringGuardKind;
    // O(V) time and O(1) scratch for V visited nodes of the validated tree.
    // Upward links return the result without a stack. The exclusive end of
    // a left subtree gives its right sibling in O(1), without scanning it.
    for (;;) {
        if (!work.consume(1))
            return {};
        if (nodes[index].kind != predicate) {
            ++index;
            continue;
        }
        auto result = matches(nodes[index].predicate, supported, speed);
        while (index != root) {
            const auto parent = nodes[index].parent;
            const auto kind = nodes[parent].kind;
            if (kind == negate) {
                result = !result;
            } else if (index == parent + 1 && (kind == all ? result : !result)) {
                index = nodes[index].end;
                break;
            }
            index = parent;
        }
        if (index == root)
            return result;
    }
}
} // namespace

SteeringBranchSelection selectSteeringBranch(std::span<const SteeringCondition> conditions,
                                             std::size_t maximumConditions,
                                             const MovementState& observed,
                                             WorkBudget& work) noexcept {
    if (conditions.size() > maximumConditions)
        return {SteeringStatus::termLimit, {}};
    if (!observed.position.finite() || !observed.velocity.finite())
        return {SteeringStatus::invalidInput, {}};
    if (!work.consume(conditions.size()))
        return {SteeringStatus::workLimit, {}};
    const auto speed = observed.velocity.length();
    if (!std::isfinite(speed))
        return {SteeringStatus::numericRange, {}};
    const bool supported = observed.support.has_value();
    std::optional<std::size_t> first;
    // O(N) time and work credits for N conditions, O(1) storage, no allocation.
    // Validate the suffix after a match so malformed conditions cannot stay
    // latent. Only the selected composition incurs strategy and scratch costs.
    for (std::size_t index = 0; index < conditions.size(); ++index) {
        const auto& condition = conditions[index];
        if (!steering_detail::validGuardCondition(condition))
            return {SteeringStatus::invalidInput, {}};
        if (!first && matches(condition, supported, speed))
            first = index;
    }
    return {SteeringStatus::ready, first.value_or(conditions.size())};
}

SteeringBranchSelection selectSteeringBranch(SteeringGuardProgram program,
                                             std::size_t conditionCount,
                                             std::size_t maximumConditions,
                                             const MovementState& observed,
                                             WorkBudget& work) noexcept {
    if (conditionCount > maximumConditions || program.nodes.size() > program.maximumNodes)
        return {SteeringStatus::termLimit, {}};
    if (!observed.position.finite() || !observed.velocity.finite())
        return {SteeringStatus::invalidInput, {}};
    if (!work.consume(program.nodes.size()))
        return {SteeringStatus::workLimit, {}};
    if (const auto status = steering_detail::validateGuardForest(program, conditionCount);
        status != SteeringStatus::ready)
        return {status, {}};
    const auto speed = observed.velocity.length();
    if (!std::isfinite(speed))
        return {SteeringStatus::numericRange, {}};
    const auto supported = observed.support.has_value();
    std::size_t root{};
    for (std::size_t branch = 0; branch < conditionCount; ++branch) {
        const auto result = evaluateGuard(program.nodes, root, supported, speed, work);
        if (!result)
            return {SteeringStatus::workLimit, {}};
        if (*result)
            return {SteeringStatus::ready, branch};
        root = program.nodes[root].end;
    }
    return {SteeringStatus::ready, conditionCount};
}

SteeringBranchSelection selectSteeringBranch(const SteeringSelection& selection,
                                             const MovementState& observed,
                                             WorkBudget& work) noexcept {
    if (!selection.hasFallback())
        return {SteeringStatus::invalidInput, {}};
    if (selection.guards)
        return selectSteeringBranch(*selection.guards,
                                    selection.choices.size() - 1,
                                    selection.maximumConditions,
                                    observed,
                                    work);
    return selectSteeringBranch(selection.conditions, selection.maximumConditions, observed, work);
}

SteeringSelectionEvaluation
SteeringRegistry::compose(const SteeringSelection& selection,
                          const MovementState& observed,
                          double interval,
                          const SteeringSettings& settings,
                          WorkBudget& work,
                          std::pmr::memory_resource& memory,
                          std::optional<SteeringEpoch> epoch) const noexcept {
    if (busy_) {
        fault_ = true;
        return {{SteeringStatus::invalidInput, {}}, {}};
    }
    if (!selection.hasFallback())
        return {{SteeringStatus::invalidInput, {}}, {}};
    const auto before = work.used();
    const auto chosen = selectSteeringBranch(selection, observed, work);
    if (!chosen.branch)
        return {{chosen.status, {}, {work.used() - before}, {}, epoch}, {}};
    auto evaluation = compose(
        selection.choices[*chosen.branch], observed, interval, settings, work, memory, epoch);
    evaluation.statistics.work = work.used() - before;
    return {evaluation, chosen.branch};
}
} // namespace rgn
