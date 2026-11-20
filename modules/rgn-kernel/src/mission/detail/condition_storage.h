// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/condition.h>
#include <vector>

namespace rgn::mission_detail {
struct ConditionStorage {
    using Operator = ConditionBuilder::Operator;
    struct Node {
        Operator operation;
        std::size_t parent, end;
        PredicateId predicate;
    };
    explicit ConditionStorage(std::pmr::memory_resource& resource) : nodes(&resource) {}
    std::pmr::vector<Node> nodes;
};
}
