// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <optional>
#include <span>

namespace rgn::detail {
enum class ForestValidity {
    valid,
    invalid,
    depthLimit
};

template <class Node, class IsLeaf, class ValidateNode>
ForestValidity validatePreorderForest(std::span<const Node> nodes,
                                      std::size_t expectedRoots,
                                      std::size_t maximumDepth,
                                      IsLeaf isLeaf,
                                      ValidateNode validateNode) noexcept {
    std::optional<std::size_t> parent;
    std::size_t depth = 1;
    std::size_t roots{};
    // N nodes: O(N) traversal and O(1) scratch. Follow only previously
    // checked parent indices. Local payload/arity validation is separate.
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
            || !validateNode(nodes, index))
            return ForestValidity::invalid;
        if (!parent && ++roots > expectedRoots)
            return ForestValidity::invalid;
        if (depth > maximumDepth)
            return ForestValidity::depthLimit;
        if (!isLeaf(node)) {
            parent = index;
            ++depth;
        }
    }
    return roots == expectedRoots ? ForestValidity::valid : ForestValidity::invalid;
}
}
