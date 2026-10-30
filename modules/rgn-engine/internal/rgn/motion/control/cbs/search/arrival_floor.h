#pragma once
namespace rgn::coordination_detail {
struct CbsFocalArrivalFloor {
    template <class Node>
    double operator()(const Node& node) const noexcept {
        return node->lowerBound;
    }
};
} // namespace rgn::coordination_detail
