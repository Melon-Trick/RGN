// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "guard_validation.h"
#include "../../../support/preorder_forest.h"
#include <cmath>

namespace rgn::steering_detail {
bool validGuardCondition(const SteeringCondition& condition) noexcept {
    using enum SteeringSupportCondition;
    return (condition.support == any || condition.support == present || condition.support == absent)
           && (condition.support != any || condition.maximumSpeed
               || condition.maximumTargetDistance)
           && (!condition.maximumSpeed
               || (std::isfinite(*condition.maximumSpeed) && *condition.maximumSpeed >= 0))
           && (!condition.maximumTargetDistance
               || (std::isfinite(*condition.maximumTargetDistance)
                   && *condition.maximumTargetDistance >= 0));
}

bool validNode(std::span<const SteeringGuardNode> nodes, std::size_t index) noexcept {
    const auto& node = nodes[index];
    const auto first = index + 1;
    using enum SteeringGuardKind;
    if (node.kind == predicate)
        return node.end == first && validGuardCondition(node.predicate);
    if (node.predicate.support != SteeringSupportCondition::any || node.predicate.maximumSpeed
        || node.predicate.maximumTargetDistance || first >= node.end)
        return false;
    const auto second = nodes[first].end;
    switch (node.kind) {
        case negate:
            return second == node.end;
        case all:
        case any:
            return second > first && second < node.end && nodes[second].end == node.end;
        default:
            return false;
    }
}

SteeringStatus validateGuardForest(SteeringGuardProgram program, std::size_t conditions) noexcept {
    switch (detail::validatePreorderForest(
        program.nodes,
        conditions,
        program.maximumDepth,
        [](const SteeringGuardNode& node) { return node.kind == SteeringGuardKind::predicate; },
        validNode)) {
        case detail::ForestValidity::valid:
            return SteeringStatus::ready;
        case detail::ForestValidity::depthLimit:
            return SteeringStatus::termLimit;
        default:
            return SteeringStatus::invalidInput;
    }
}

} // namespace rgn::steering_detail
