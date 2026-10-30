#pragma once
#include <algorithm>
#include <compare>
#include <concepts>
#include <span>
namespace rgn::foundation_detail {
// Borrow two live immutable sequences for this synchronous call. Compare scalar
// integral values lexicographically, then lengths; signedness belongs to Value,
// never to object bytes. Empty/prefix/self comparisons are supported. No storage,
// allocation, host callback, work charge or retained pointer. The standard kernel
// uses an explicit scalar comparator, including for unsigned byte sequences.
template <std::integral Value>
constexpr std::strong_ordering compareIntegralSequences(std::span<const Value> first,
                                                        std::span<const Value> second) noexcept {
    return std::lexicographical_compare_three_way(
        first.begin(), first.end(), second.begin(), second.end(), [](Value a, Value b) noexcept {
            return a <=> b;
        });
}
} // namespace rgn::foundation_detail
