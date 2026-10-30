#pragma once
namespace rgn::coordination_detail {
// Existing physical arrival objective guides eligibility; this preference
// makes no admissibility claim and never changes the shared lower bound.
struct CbsFocalArrivalPreference {
    template <class Node>
    bool operator()(const Node& a, const Node& b) const noexcept {
        return a->cost != b->cost               ? a->cost > b->cost
               : a->lowerBound != b->lowerBound ? a->lowerBound < b->lowerBound
                                                : a->serial < b->serial;
    }
};
} // namespace rgn::coordination_detail
