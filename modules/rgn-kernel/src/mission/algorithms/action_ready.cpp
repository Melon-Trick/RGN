// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/action_storage.h"

namespace rgn::mission_detail {
namespace {
using Operation = ActionPlanStorage::Operation;

std::size_t
nextSibling(const ActionPlanStorage& plan, std::size_t index, WorkBudget& work) noexcept {
    while (index != 0) {
        if (!work.consume(1))
            return plan.nodes.size();
        const auto& node = plan.nodes[index];
        const auto& parent = plan.nodes[node.parent];
        if (parent.operation == Operation::parallel && node.end < parent.end)
            return node.end;
        index = node.parent;
    }
    return plan.nodes.size();
}
}

ReadyAction chooseAction(const ActionRunStorage& run, WorkBudget& work) noexcept {
    const auto& plan = *run.plan;
    bool blockedResource{};
    // N visited nodes and C inspected claims: O(N + C) time, O(1)
    // scratch. Subtree ends skip completed branches. Each followed edge
    // is entered and left at most once; sequences visit one child only.
    for (std::size_t index = 0; index < plan.nodes.size();) {
        if (!work.consume(1))
            break;
        const auto& node = plan.nodes[index];
        const auto& state = run.nodes[index];
        if (state.remaining != 0) {
            if (node.operation != Operation::invoke) {
                index = state.nextChild;
                continue;
            }
            if (state.phase == ActionLeafPhase::pending) {
                const auto& schema = plan.actions[node.schema];
                const auto claims = claimRange(plan, schema);
                if (!work.consume(claims.size()))
                    break;
                bool available = true;
                for (const auto& claim : claims) {
                    if (run.claimed[claim.slot]) {
                        available = false;
                        break;
                    }
                }
                if (available)
                    return {index, MissionActionWait::none};
                blockedResource = true;
            }
        }
        index = nextSibling(plan, index, work);
    }
    return {{}, blockedResource ? MissionActionWait::resource : MissionActionWait::receipt};
}
}
