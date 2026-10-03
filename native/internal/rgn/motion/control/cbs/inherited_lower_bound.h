#pragma once

#include <algorithm>

namespace rgn::coordination_detail {
// Pure calculation contract: finite, absolute admissible arrival estimates over
// a parent feasible set and a child subset. Their maximum remains admissible on
// the child; no history storage, allocation or additional oracle call. Compose
// before frontier insertion, never mutate a retained priority key. A conflict-free
// child's exact objective dominates every admissible ancestor estimate.
struct CbsInheritedLowerBound {
    static double combine(double estimate, double ancestor) {
        return std::max(estimate, ancestor);
    }
};
} // namespace rgn::coordination_detail
