// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/decision.h>
#include <vector>

namespace rgn::mission_detail {
struct DecisionStorage {
    struct Case {
        Condition condition;
        DecisionBranch branch;
    };
    explicit DecisionStorage(std::pmr::memory_resource& resource) : cases(&resource) {}
    std::pmr::vector<Case> cases;
    std::optional<DecisionBranch> fallback, unknown;
};
}
