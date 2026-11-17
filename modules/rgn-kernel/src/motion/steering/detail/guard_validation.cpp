// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "guard_validation.h"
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
    const auto nodes = program.nodes;
    std::optional<std::size_t> parent;
    std::size_t depth = 1;
    std::size_t roots{};
    // O(N) time and O(1) scratch. Each opened operator is closed at most
    // once. Follow only already-validated backwards parent indices.
    for (std::size_t index = 0; index < nodes.size(); ++index) {
        while (parent && nodes[*parent].end == index) {
            const auto next = nodes[*parent].parent;
            if (next == *parent)
                parent.reset();
            else
                parent = next;
            --depth;
        }
        const auto& node = nodes[index];
        const auto limit = parent ? nodes[*parent].end : nodes.size();
        if (node.parent != parent.value_or(index) || node.end <= index || node.end > limit
            || !validNode(nodes, index))
            return SteeringStatus::invalidInput;
        if (!parent && ++roots > conditions)
            return SteeringStatus::invalidInput;
        if (depth > program.maximumDepth)
            return SteeringStatus::termLimit;
        if (node.kind != SteeringGuardKind::predicate) {
            parent = index;
            ++depth;
        }
    }
    return roots == conditions ? SteeringStatus::ready : SteeringStatus::invalidInput;
}

} // namespace rgn::steering_detail
