#pragma once
#include <rgn/motion/control/cbs/search/arrival_floor.h>
#include <rgn/motion/control/cbs/search/arrival_preference.h>
#include <rgn/motion/control/cbs/search/factor_bound.h>
#include <rgn/planning/coordination/frontier/focal.h>

#include <memory_resource>

namespace rgn::coordination_detail {
// Factory carries a validated factor by value. Each bound construction value
// and Open owns its copy; common search and domains are never duplicated.
struct CbsBoundedArrivalOpenFactory {
    CbsFocalFactorBound ceiling;
    explicit CbsBoundedArrivalOpenFactory(double factor) : ceiling(factor) {}
    template <class Node>
    struct Bound {
        using Open = CbsFocalOpen<Node,
                                  CbsFocalArrivalFloor,
                                  CbsFocalFactorBound,
                                  CbsFocalArrivalPreference>;
        CbsFocalFactorBound ceiling;
        Open make(std::pmr::memory_resource* memory) const {
            return Open(memory, ceiling);
        }
    };
    template <class Node, class Greater>
    Bound<Node> bind() const {
        return {ceiling};
    }
};
} // namespace rgn::coordination_detail
