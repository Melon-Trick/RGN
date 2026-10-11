#pragma once
#include <rgn/framework/ordering/guarded_interpolation_upper_bound.h>
#include <rgn/framework/ordering/upper_bound_contract.h>

#include <cstddef>

namespace rgn::framework_detail {
// Central stateless composition. Domain adapters supply their own exact read
// semantics (raw or shifted time); no world types or timestamp conversion here.
template <OrderedBinary64Read Read, class Admit, class Lookup = GuardedInterpolationUpperBound>
    requires OrderedBinary64UpperBound<Lookup, Read, Admit>
std::size_t orderedUpperBound(std::size_t count,
                              double target,
                              const Read& read,
                              const Admit& admit,
                              bool firstExcluded = false,
                              const Lookup& lookup = {}) {
    return lookup(count, target, read, admit, firstExcluded);
}
} // namespace rgn::framework_detail
