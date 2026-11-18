// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "box_index.h"
#include <algorithm>
#include <array>
#include <bit>
#include <numeric>

namespace rgn::studio {
namespace {
constexpr std::size_t leafCapacity = 4;
struct WorkLimit {};

void charge(WorkBudget& work, std::size_t operations = 1) {
    if (!work.consume(operations))
        throw WorkLimit{};
}

double component(Vec3 value, std::size_t axis) noexcept {
    return std::array{value.x, value.y, value.z}[axis];
}
}

BoxIndex::BoxIndex(std::span<const Aabb> boxes, std::pmr::memory_resource& memory)
    : boxes_(boxes), order_(&memory), nodes_(&memory) {}

std::optional<BoxIndex>
BoxIndex::build(std::span<const Aabb> boxes, WorkBudget& work, std::pmr::memory_resource& memory) {
    BoxIndex index(boxes, memory);
    if (boxes.size() <= leafCapacity)
        return index;
    try {
        // Median splits give O(log B) recursion. Bound the complete tree at
        // that depth before allocating. Each solid has one index, and both
        // vectors reserve once, O(B) retained PMR and no second build array.
        charge(work, boxes.size());
        const auto leaves = std::bit_ceil((boxes.size() - 1) / leafCapacity + 1);
        index.nodes_.reserve(2 * leaves - 1);
        index.order_.resize(boxes.size());
        std::iota(index.order_.begin(), index.order_.end(), std::size_t{});
        index.partition(0, boxes.size(), work);
        return index;
    } catch (const WorkLimit&) {
        return {};
    }
}

void BoxIndex::partition(std::size_t begin, std::size_t end, WorkBudget& work) {
    charge(work, end - begin);
    auto bounds = boxes_[order_[begin]];
    for (std::size_t slot = begin + 1; slot < end; ++slot)
        bounds = bounds.merged(boxes_[order_[slot]]);
    const auto node = nodes_.size();
    nodes_.push_back({bounds, node + 1, begin, end});
    if (end - begin <= leafCapacity)
        return;
    const auto extent = bounds.maximum() - bounds.minimum();
    std::size_t axis = extent.y > extent.x ? 1 : 0;
    if (extent.z > component(extent, axis))
        axis = 2;
    const auto center = [&](std::size_t id) {
        return std::midpoint(component(boxes_[id].minimum(), axis),
                             component(boxes_[id].maximum(), axis));
    };
    const auto middle = std::midpoint(begin, end);
    // Average O(B log B) build for B boxes with nth_element. The work grant
    // bounds comparisons even for a pathological partition. Ties use IDs.
    std::nth_element(order_.begin() + begin,
                     order_.begin() + middle,
                     order_.begin() + end,
                     [&](std::size_t a, std::size_t b) {
                         charge(work);
                         const auto left = center(a), right = center(b);
                         return left == right ? a < b : left < right;
                     });
    partition(begin, middle, work);
    partition(middle, end, work);
    nodes_[node] = {bounds, nodes_.size(), 0, 0};
}
} // namespace rgn::studio
