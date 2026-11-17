// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include "detail/guard_validation.h"
#include <cmath>

namespace rgn {
namespace {

class GuardEvaluation {
public:
    GuardEvaluation(const MovementState& observed,
                    double speed,
                    const SteeringGuardObservation& observation,
                    WorkBudget& work) noexcept
        : observed_(observed), speed_(speed), observation_(observation), work_(work) {}

    [[nodiscard]] SteeringStatus status() const noexcept {
        return status_;
    }

    bool matches(const SteeringCondition& condition) noexcept {
        using enum SteeringSupportCondition;
        if ((condition.support != any
             && (condition.support == present) != observed_.support.has_value())
            || (condition.maximumSpeed && speed_ > *condition.maximumSpeed))
            return false;
        if (!condition.maximumTargetDistance)
            return true;
        // One O(1) query and norm per selection, O(1) scratch, no allocation.
        // Short-circuited predicates need neither the observation nor its credit.
        if (!distance_)
            status_ = measureDistance();
        return distance_ && *distance_ <= *condition.maximumTargetDistance;
    }

private:
    SteeringStatus measureDistance() noexcept {
        if (!work_.consume(1))
            return SteeringStatus::workLimit;
        const auto& [target, expected] = observation_;
        if (!target || !expected || !expected->frame.identity || !expected->frame.revision
            || !target->epoch.frame.identity || !target->epoch.frame.revision
            || !std::isfinite(expected->time) || !std::isfinite(target->epoch.time)
            || !target->position.finite())
            return SteeringStatus::invalidInput;
        if (target->epoch != *expected)
            return SteeringStatus::staleTarget;
        const auto distance = (target->position - observed_.position).length();
        if (!std::isfinite(distance))
            return SteeringStatus::numericRange;
        distance_ = distance;
        return SteeringStatus::ready;
    }

    const MovementState& observed_;
    double speed_;
    const SteeringGuardObservation& observation_;
    WorkBudget& work_;
    std::optional<double> distance_;
    SteeringStatus status_{SteeringStatus::ready};
};

std::optional<bool> evaluateGuard(std::span<const SteeringGuardNode> nodes,
                                  std::size_t root,
                                  GuardEvaluation& evaluation,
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
        auto result = evaluation.matches(nodes[index].predicate);
        if (evaluation.status() != SteeringStatus::ready)
            return {};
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
                                             WorkBudget& work,
                                             const SteeringGuardObservation& observation) noexcept {
    if (conditions.size() > maximumConditions)
        return {SteeringStatus::termLimit, {}};
    if (!observed.position.finite() || !observed.velocity.finite())
        return {SteeringStatus::invalidInput, {}};
    if (!work.consume(conditions.size()))
        return {SteeringStatus::workLimit, {}};
    const auto speed = observed.velocity.length();
    if (!std::isfinite(speed))
        return {SteeringStatus::numericRange, {}};
    GuardEvaluation evaluation(observed, speed, observation, work);
    std::optional<std::size_t> first;
    // O(N) time and work credits for N conditions, O(1) storage, no allocation.
    // Validate the suffix after a match so malformed conditions cannot stay
    // latent. Only the selected composition incurs strategy and scratch costs.
    for (std::size_t index = 0; index < conditions.size(); ++index) {
        const auto& condition = conditions[index];
        if (!steering_detail::validGuardCondition(condition))
            return {SteeringStatus::invalidInput, {}};
        if (!first && evaluation.status() == SteeringStatus::ready && evaluation.matches(condition))
            first = index;
    }
    if (evaluation.status() != SteeringStatus::ready)
        return {evaluation.status(), {}};
    return {SteeringStatus::ready, first.value_or(conditions.size())};
}

SteeringBranchSelection selectSteeringBranch(SteeringGuardProgram program,
                                             std::size_t conditionCount,
                                             std::size_t maximumConditions,
                                             const MovementState& observed,
                                             WorkBudget& work,
                                             const SteeringGuardObservation& observation) noexcept {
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
    GuardEvaluation evaluation(observed, speed, observation, work);
    std::size_t root{};
    for (std::size_t branch = 0; branch < conditionCount; ++branch) {
        const auto result = evaluateGuard(program.nodes, root, evaluation, work);
        if (evaluation.status() != SteeringStatus::ready)
            return {evaluation.status(), {}};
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
                                             WorkBudget& work,
                                             std::optional<SteeringEpoch> epoch) noexcept {
    if (!selection.hasFallback())
        return {SteeringStatus::invalidInput, {}};
    const SteeringGuardObservation observation{selection.guardTarget, epoch};
    if (selection.guards)
        return selectSteeringBranch(*selection.guards,
                                    selection.choices.size() - 1,
                                    selection.maximumConditions,
                                    observed,
                                    work,
                                    observation);
    return selectSteeringBranch(
        selection.conditions, selection.maximumConditions, observed, work, observation);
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
    const auto chosen = selectSteeringBranch(selection, observed, work, epoch);
    if (!chosen.branch)
        return {{chosen.status, {}, {work.used() - before}, {}, epoch}, {}};
    auto evaluation = compose(
        selection.choices[*chosen.branch], observed, interval, settings, work, memory, epoch);
    evaluation.statistics.work = work.used() - before;
    return {evaluation, chosen.branch};
}
} // namespace rgn
