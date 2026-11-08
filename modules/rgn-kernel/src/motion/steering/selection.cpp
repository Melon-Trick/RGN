// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include <cmath>

namespace rgn {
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
        using enum SteeringSupportCondition;
        if ((condition.support != any && condition.support != present
             && condition.support != absent)
            || (condition.support == any && !condition.maximumSpeed)
            || (condition.maximumSpeed
                && (!std::isfinite(*condition.maximumSpeed) || *condition.maximumSpeed < 0)))
            return {SteeringStatus::invalidInput, {}};
        if (!first && (condition.support == any || (condition.support == present) == supported)
            && (!condition.maximumSpeed || speed <= *condition.maximumSpeed))
            first = index;
    }
    return {SteeringStatus::ready, first.value_or(conditions.size())};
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
    if (selection.choices.empty() || selection.conditions.size() != selection.choices.size() - 1)
        return {{SteeringStatus::invalidInput, {}}, {}};
    const auto before = work.used();
    const auto chosen =
        selectSteeringBranch(selection.conditions, selection.maximumConditions, observed, work);
    if (!chosen.branch)
        return {{chosen.status, {}, {work.used() - before}, {}, epoch}, {}};
    auto evaluation = compose(
        selection.choices[*chosen.branch], observed, interval, settings, work, memory, epoch);
    evaluation.statistics.work = work.used() - before;
    return {evaluation, chosen.branch};
}
} // namespace rgn
