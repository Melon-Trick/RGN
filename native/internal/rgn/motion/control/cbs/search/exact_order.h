#pragma once
#include <memory>
namespace rgn::coordination_detail {
// Minimum admissible floor, then maximum current objective, then oldest serial.
// Immutable admitted node priorities; no geometry, accounting or allocation.
template <class Node>
struct CbsNodeGreater {
    bool operator()(const std::shared_ptr<Node>& a, const std::shared_ptr<Node>& b) const {
        return a->lowerBound != b->lowerBound ? a->lowerBound > b->lowerBound
               : a->cost != b->cost           ? a->cost < b->cost
                                              : a->serial > b->serial;
    }
};
} // namespace rgn::coordination_detail
