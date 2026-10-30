#pragma once
#include <rgn/framework/ordering/integral_sequence.h>

#include <algorithm>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>
namespace rgn_test::integral_order {
using rgn::foundation_detail::compareIntegralSequences;
inline void require(bool condition) {
    if (!condition)
        throw std::runtime_error("integral scalar order changed");
}
template <class Value>
std::strong_ordering independent(std::span<const Value> a, std::span<const Value> b) {
    const auto common = std::min(a.size(), b.size());
    for (std::size_t i = 0; i < common; ++i) {
        if (a[i] < b[i])
            return std::strong_ordering::less;
        if (a[i] > b[i])
            return std::strong_ordering::greater;
    }
    return a.size() < b.size()   ? std::strong_ordering::less
           : a.size() > b.size() ? std::strong_ordering::greater
                                 : std::strong_ordering::equal;
}
template <class Value>
std::vector<Value> palette() {
    std::vector<Value> values{std::numeric_limits<Value>::min(),
                              std::numeric_limits<Value>::max(),
                              Value{0},
                              Value{1},
                              Value{2}};
    if constexpr (std::is_signed_v<Value>) {
        values.push_back(Value{-1});
        values.push_back(Value{-2});
    } else {
        values.push_back(static_cast<Value>(std::numeric_limits<Value>::max() - 1));
        values.push_back(static_cast<Value>(std::numeric_limits<Value>::max() / 2 + 1));
    }
    return values;
}
template <class Value>
std::vector<std::vector<Value>> sequences() {
    const auto values = palette<Value>();
    std::vector<std::vector<Value>> result(1);
    for (std::size_t length = 1, power = 7; length <= 3; ++length, power *= 7)
        for (std::size_t encoded = 0; encoded < power; ++encoded) {
            auto cursor = encoded;
            std::vector<Value> row;
            for (std::size_t i = 0; i < length; ++i) {
                row.push_back(values[cursor % 7]);
                cursor /= 7;
            }
            result.push_back(std::move(row));
        }
    return result;
}
template <class Value>
std::size_t verify() {
    const auto values = sequences<Value>();
    std::size_t checks{};
    static_assert(noexcept(compareIntegralSequences<Value>({}, {})));
    for (const auto& a : values)
        for (const auto& b : values) {
            const auto expected = independent<Value>(a, b);
            require(compareIntegralSequences<Value>(a, b) == expected);
            require((a <=> b) == expected);
            require(compareIntegralSequences<Value>(b, a) == independent<Value>(b, a));
            require((compareIntegralSequences<Value>(a, b) == 0) == (a == b));
            ++checks;
        }
    std::vector<Value> larger(257, std::numeric_limits<Value>::max());
    for (std::size_t length : {0U, 1U, 3U, 12U, 24U, 64U, 128U, 256U}) {
        const auto view = std::span<const Value>(larger).first(length);
        require(compareIntegralSequences<Value>(view, view) == std::strong_ordering::equal);
        require(compareIntegralSequences<Value>(view, std::span<const Value>(larger))
                == std::strong_ordering::less);
        ++checks;
    }
    return checks;
}
inline void verify() {
    std::size_t checks{};
    checks += verify<std::int8_t>();
    checks += verify<std::uint8_t>();
    checks += verify<std::int16_t>();
    checks += verify<std::uint16_t>();
    checks += verify<std::int64_t>();
    checks += verify<std::uint64_t>();
    std::cout << "integral_types=6 exhaustive_pairs=" << checks
              << " independent_order=exact signed_and_high_bit=exact empty_prefix_self=exact\n";
}

} // namespace rgn_test::integral_order
