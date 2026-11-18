// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/support/work_budget.h>
#include <rgn/world/geometry.h>
#include <memory_resource>
#include <span>
#include <vector>

namespace rgn::studio {
// Immutable broad phase. Borrowed solids and the PMR resource outlive the index.
class BoxIndex {
public:
    static std::optional<BoxIndex>
    build(std::span<const Aabb>, WorkBudget&, std::pmr::memory_resource&);
    BoxIndex(BoxIndex&&) noexcept = default;
    std::span<const Aabb> boxes() const noexcept {
        return boxes_;
    }

    // For V visited nodes and K tested leaf boxes, O(V+K) work and O(1)
    // scratch. Worst case O(B) for B solids. Each test is charged, including
    // rejected nodes. Closed overlap makes skipping descendants conservative.
    // A visitor returning false has reached a conclusive result. False from
    // this method means the work grant prevented completion.
    template <class Visitor>
    bool visitOverlapping(const Aabb& query, WorkBudget& work, Visitor visitor) const {
        const auto inspect = [&](const Aabb& box) { return !box.overlaps(query) || visitor(box); };
        if (nodes_.empty()) {
            for (const auto& box : boxes_) {
                if (!work.consume(1))
                    return false;
                if (!inspect(box))
                    return true;
            }
        }
        for (std::size_t index = 0; index < nodes_.size();) {
            if (!work.consume(1))
                return false;
            const auto& node = nodes_[index];
            if (!node.bounds.overlaps(query)) {
                index = node.escape;
                continue;
            }
            for (std::size_t slot = node.begin; slot < node.end; ++slot) {
                if (!work.consume(1))
                    return false;
                if (!inspect(boxes_[order_[slot]]))
                    return true;
            }
            ++index;
        }
        return true;
    }

private:
    struct Node {
        Aabb bounds;
        std::size_t escape, begin, end;
    };
    BoxIndex(std::span<const Aabb>, std::pmr::memory_resource&);
    void partition(std::size_t begin, std::size_t end, WorkBudget&);
    std::span<const Aabb> boxes_;
    std::pmr::vector<std::size_t> order_;
    std::pmr::vector<Node> nodes_;
};
} // namespace rgn::studio
