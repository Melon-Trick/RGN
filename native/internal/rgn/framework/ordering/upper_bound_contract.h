#pragma once

#include <concepts>
#include <cstddef>

namespace rgn::framework_detail {
// Synchronous borrowed nondecreasing binary64 sequence. Read covers [0,count),
// does not mutate it, and may throw. NaN elements are outside this contract.
template <class Read>
concept OrderedBinary64Read = requires(const Read& read, std::size_t index) {
    { read(index) } -> std::same_as<double>;
};
// Exact first index with target < read(index), or count. Each element inspected
// admits one unit before reading; callback exceptions propagate, never return a
// partial index. No allocations, retained callbacks or shared state; O(log n)
// worst-case reads with a bounded speculative constant. Duplicate values and
// infinite targets/elements follow the same strict comparison semantics.
// firstExcluded admits that index zero cannot be the result (count==0 is empty).
// The caller already established !(target < read(0)); no inspection or admission
// is transferred to this call. This preserves a known lower binary bracket.
template <class Lookup, class Read, class Admit>
concept OrderedBinary64UpperBound = OrderedBinary64Read<Read>
                                    && requires(const Lookup& lookup,
                                                std::size_t count,
                                                double target,
                                                const Read& read,
                                                const Admit& admit,
                                                bool firstExcluded) {
                                           { admit() } -> std::same_as<void>;
                                           {
                                               lookup(count, target, read, admit, firstExcluded)
                                           } -> std::same_as<std::size_t>;
                                       };
} // namespace rgn::framework_detail
