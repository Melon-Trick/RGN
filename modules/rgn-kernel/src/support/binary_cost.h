// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <compare>
#include <cstdint>
#include <limits>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace rgn::detail {
// Exact NONNEGATIVE sum of finite binary64 inputs. Private arithmetic, not a
// search policy or an arbitrary-precision framework. Infinity means unreachable;
// a finite sum above max binary64 is an explicit range refusal, never infinity.
// No quantization/epsilon. Normalized odd coefficient * 2^exponent is canonical.
// Common <=64-bit coefficients allocate nothing. Wide immutable coefficients
// share O(L) words (no prefix/history chain), charged INCLUDING controls to the
// supplied owner's PMR. Its lifetime exceeds every copy. L<=wordCapacity=33.
// Small add/compare/round: O(1). Wide add/compare: O(L), round O(1); allocator
// costs additional. Add uses one fixed 33-word stack array, NOT dynamic scratch
// or a maximal per-record accumulator. This structural stack/control is separate
// from PMR payload metrics. Float products/model evaluation are not made exact.
class BinaryCost {
    static_assert(sizeof(double) == sizeof(std::uint64_t) && std::numeric_limits<double>::is_iec559
                  && std::numeric_limits<double>::radix == 2
                  && std::numeric_limits<double>::digits == 53
                  && std::numeric_limits<double>::max_exponent == 1024
                  && (std::endian::native == std::endian::little
                      || std::endian::native == std::endian::big));
    static constexpr int fractionBits = std::numeric_limits<double>::digits - 1;
    static constexpr int minimumExponent =
        std::numeric_limits<double>::min_exponent - std::numeric_limits<double>::digits;
    static constexpr int infiniteExponent = std::numeric_limits<int>::max();
    struct Small {
        std::uint64_t coefficient;
        int exponent;
    };
    struct Wide {
        int exponent;
        std::pmr::vector<std::uint64_t> words;
        Wide(int e, std::span<const std::uint64_t> values, std::pmr::memory_resource* memory)
            : exponent(e), words(values.begin(), values.end(), memory) {}
    };
    std::variant<Small, std::shared_ptr<const Wide>> value_{Small{0, infiniteExponent}};
    explicit BinaryCost(Small small) noexcept : value_(small) {}
    int exponent() const noexcept {
        return std::holds_alternative<Small>(value_) ? std::get<Small>(value_).exponent
                                                     : std::get<1>(value_)->exponent;
    }
    std::size_t size() const noexcept {
        return std::holds_alternative<Small>(value_) ? 1 : std::get<1>(value_)->words.size();
    }
    std::uint64_t word(int index) const noexcept {
        if (index < 0)
            return 0;
        if (const auto* small = std::get_if<Small>(&value_))
            return index == 0 ? small->coefficient : 0;
        const auto& words = std::get<1>(value_)->words;
        return std::size_t(index) < words.size() ? words[index] : 0;
    }
    bool zero() const noexcept {
        return exponent() == 0 && word(0) == 0;
    }
    int width() const noexcept {
        return int((size() - 1) * 64) + std::bit_width(word(int(size() - 1)));
    }
    std::uint64_t aligned(int base, int index) const noexcept {
        const auto difference = exponent() - base, shift = difference % 64,
                   offset = index - difference / 64;
        const auto low = word(offset) << shift;
        return shift && offset > 0 ? low | (word(offset - 1) >> (64 - shift)) : low;
    }
    std::uint64_t shifted(int shift) const noexcept {
        const auto index = shift / 64, bits = shift % 64;
        const auto low = word(index) >> bits;
        return bits ? low | (word(index + 1) << (64 - bits)) : low;
    }
    static Small normalized(std::uint64_t coefficient, int exponent) noexcept {
        if (!coefficient)
            return {0, 0};
        const auto trailing = std::countr_zero(coefficient);
        return {coefficient >> trailing, exponent + trailing};
    }
    static int compare(const BinaryCost& a, const BinaryCost& b) noexcept {
        if (!a.finite() || !b.finite())
            return int(!a.finite()) - int(!b.finite());
        if (a.zero() || b.zero())
            return int(!a.zero()) - int(!b.zero());
        const auto highA = a.exponent() + a.width(), highB = b.exponent() + b.width();
        if (highA != highB)
            return highA < highB ? -1 : 1;
        if (const auto* first = std::get_if<Small>(&a.value_))
            if (const auto* last = std::get_if<Small>(&b.value_)) {
                const auto x = first->coefficient << (64 - std::bit_width(first->coefficient));
                const auto y = last->coefficient << (64 - std::bit_width(last->coefficient));
                return x < y ? -1 : x > y ? 1 : 0;
            }
        const auto base = std::min(a.exponent(), b.exponent());
        for (int index = (highA - base - 1) / 64; index >= 0; --index) {
            const auto x = a.aligned(base, index), y = b.aligned(base, index);
            if (x != y)
                return x < y ? -1 : 1;
        }
        return 0;
    }

public:
    static constexpr std::size_t wordCapacity =
        (std::numeric_limits<double>::max_exponent - minimumExponent + 1 + 63) / 64;
    BinaryCost() noexcept = default;
    // Preconditions already enforced at host-input boundaries. Internal only.
    BinaryCost(double value) noexcept {
        assert(std::isfinite(value) && value >= 0);
        const auto bits = std::bit_cast<std::uint64_t>(value);
        const auto field = (bits >> fractionBits) & 0x7ffU;
        const auto coefficient = (bits & ((std::uint64_t{1} << fractionBits) - 1))
                                 | (field ? (std::uint64_t{1} << fractionBits) : 0);
        value_ = normalized(coefficient,
                            field ? int(field) - (std::numeric_limits<double>::max_exponent - 1)
                                        - fractionBits
                                  : minimumExponent);
    }
    bool finite() const noexcept {
        return exponent() != infiniteExponent;
    }
    friend bool operator==(const BinaryCost& a, const BinaryCost& b) noexcept {
        return compare(a, b) == 0;
    }
    friend std::strong_ordering operator<=>(const BinaryCost& a, const BinaryCost& b) noexcept {
        const auto order = compare(a, b);
        return order < 0   ? std::strong_ordering::less
               : order > 0 ? std::strong_ordering::greater
                           : std::strong_ordering::equal;
    }
    double rounded() const noexcept {
        if (!finite())
            return std::numeric_limits<double>::infinity();
        if (zero())
            return 0;
        const auto length = width(), shift = std::max(0, length - 53);
        auto top = shifted(shift);
        auto power = exponent() + shift;
        // Canonical coefficient is odd: when shift>1 the sticky low part is
        // nonzero. Read only top/guard bits; ties round to an even significand.
        if (shift && ((word((shift - 1) / 64) >> ((shift - 1) % 64)) & 1)
            && (shift > 1 || (top & 1)))
            ++top;
        if (top == (std::uint64_t{1} << 53)) {
            top >>= 1;
            ++power;
        }
        const auto width = std::bit_width(top), high = power + width - 1;
        // Encode bits directly: output nearest/even is independent of the
        // host's active floating rounding mode or denormal arithmetic controls.
        if (high < std::numeric_limits<double>::min_exponent - 1)
            return std::bit_cast<double>(top << (power - minimumExponent));
        const auto field = std::uint64_t(high + (std::numeric_limits<double>::max_exponent - 1));
        const auto fraction = (top << (53 - width)) & ((std::uint64_t{1} << fractionBits) - 1);
        return std::bit_cast<double>((field << fractionBits) | fraction);
    }
    // Validate a retained path link without building another wide owner.
    // For L aligned words, O(L) time/O(1) temporary and retained storage, zero
    // allocations. Nonnegative finite inputs, canonical representations and
    // bounded binary64 exponent range are required; no callback/PMR costs here.
    // This replaces sum()+comparison at verification, not search relaxation.
    static bool
    sumEquals(const BinaryCost& a, const BinaryCost& b, const BinaryCost& target) noexcept {
        if (!a.finite() || !b.finite())
            return !target.finite();
        if (!target.finite())
            return false;
        if (a.zero())
            return b == target;
        if (b.zero())
            return a == target;
        if (target.zero())
            return false;
        const auto base = std::min({a.exponent(), b.exponent(), target.exponent()});
        const auto high = std::max({a.exponent() + a.width(),
                                    b.exponent() + b.width(),
                                    target.exponent() + target.width()});
        const auto count = (high - base + 63) / 64;
        std::uint64_t carry{};
        for (int index = 0; index < count; ++index) {
            const auto x = a.aligned(base, index), y = b.aligned(base, index), partial = x + y,
                       total = partial + carry;
            carry = (partial < x) || (total < partial);
            if (total != target.aligned(base, index))
                return false;
        }
        return carry == 0;
    }
    static std::optional<BinaryCost>
    sum(const BinaryCost& a, const BinaryCost& b, std::pmr::memory_resource& memory) {
        if (!a.finite() || !b.finite())
            return BinaryCost{};
        if (a.zero())
            return b;
        if (b.zero())
            return a;
        if (const auto* first = std::get_if<Small>(&a.value_))
            if (const auto* last = std::get_if<Small>(&b.value_)) {
                auto high = *first, low = *last;
                if (high.exponent < low.exponent)
                    std::swap(high, low);
                const auto shift = high.exponent - low.exponent;
                const auto maximum = std::numeric_limits<std::uint64_t>::max();
                if (shift < 64 && high.coefficient <= (maximum >> shift)) {
                    const auto moved = high.coefficient << shift;
                    if (moved <= maximum - low.coefficient) {
                        const auto result =
                            BinaryCost(normalized(moved + low.coefficient, low.exponent));
                        return result <= BinaryCost(std::numeric_limits<double>::max())
                                   ? std::optional{result}
                                   : std::nullopt;
                    }
                }
            }
        std::array<std::uint64_t, wordCapacity> words{};
        const auto base = std::min(a.exponent(), b.exponent());
        auto count =
            (std::max(a.exponent() + a.width(), b.exponent() + b.width()) - base + 63) / 64;
        std::uint64_t carry{};
        for (int i = 0; i < count; ++i) {
            const auto x = a.aligned(base, i), y = b.aligned(base, i), partial = x + y,
                       total = partial + carry;
            carry = (partial < x) || (total < partial);
            words[i] = total;
        }
        if (carry) {
            assert(std::size_t(count) < words.size());
            words[count++] = carry;
        }
        int first{};
        while (words[first] == 0)
            ++first;
        const auto trailing = std::countr_zero(words[first]);
        const auto exponent = base + first * 64 + trailing;
        const auto used = count - first;
        for (int i = 0; i < used; ++i) {
            words[i] = words[first + i] >> trailing;
            if (trailing && first + i + 1 < count)
                words[i] |= words[first + i + 1] << (64 - trailing);
        }
        count = used;
        while (count > 1 && !words[count - 1])
            --count;
        const auto high = exponent + (count - 1) * 64 + std::bit_width(words[count - 1]) - 1;
        if (high >= std::numeric_limits<double>::max_exponent)
            return {};
        const auto maxExponent = std::numeric_limits<double>::max_exponent - 53;
        if (high == std::numeric_limits<double>::max_exponent - 1 && exponent < maxExponent) {
            const auto shift = maxExponent - exponent, index = shift / 64, bits = shift % 64;
            auto head = words[index] >> bits;
            if (bits && index + 1 < count)
                head |= words[index + 1] << (64 - bits);
            if (head == ((std::uint64_t{1} << 53) - 1))
                return {};
        }
        if (count == 1)
            return BinaryCost(Small{words[0], exponent});
        BinaryCost result;
        result.value_ = std::allocate_shared<Wide>(
            std::pmr::polymorphic_allocator<Wide>(&memory),
            exponent,
            std::span<const std::uint64_t>(words.data(), std::size_t(count)),
            &memory);
        return result;
    }
};
} // namespace rgn::detail
