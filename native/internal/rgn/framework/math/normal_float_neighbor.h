#pragma once
#include <bit>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>

namespace rgn::framework_detail {
// Pure adjacent-value contract: nextafter(value, positive zero or infinity).
// Interior binary64 normals step by one magnitude bit without arithmetic, flags
// or errno changes. Zeros (including -0), normal/subnormal and overflow
// transitions, subnormals, infinities and NaNs use the host library.
// Layout is checked at compile time; other representations and fast-math fall
// back. No allocation, retained state, rounding-mode mutation or configuration.
struct NormalFloatNeighbor {
    template <std::floating_point Real>
    static Real towardZero(Real value) noexcept {
        return adjacent<false>(value);
    }
    template <std::floating_point Real>
    static Real towardPositiveInfinity(Real value) noexcept {
        return adjacent<true>(value);
    }

private:
    template <bool Increasing, std::floating_point Real>
    static Real adjacent(Real value) noexcept {
#if !defined(__FAST_MATH__)
        using Limits = std::numeric_limits<Real>;
        using Word = std::uint64_t;
        if constexpr (sizeof(Real) == sizeof(Word) && Limits::is_iec559 && Limits::radix == 2
                      && Limits::digits < std::numeric_limits<Word>::digits) {
            // IEC binary encoding: exponent bias is max_exponent-1, followed by
            // digits-1 fraction bits. Verify the native integer/float byte layout.
            constexpr Word oneBits = Word(Limits::max_exponent - 1) << (Limits::digits - 1);
            if constexpr (std::bit_cast<Word>(Real{1}) == oneBits) {
                constexpr Word magnitudeMask = std::numeric_limits<Word>::max() >> 1;
                constexpr Word smallestNormal = std::bit_cast<Word>(Limits::min());
                // Increasing positive max would overflow; increasing negative
                // min would enter subnormals. Delegate both boundary magnitudes.
                constexpr Word upper =
                    std::bit_cast<Word>(Increasing ? Limits::max() : Limits::infinity());
                const Word bits = std::bit_cast<Word>(value), magnitude = bits & magnitudeMask;
                if (magnitude > smallestNormal && magnitude < upper) {
                    if constexpr (Increasing)
                        return std::bit_cast<Real>((bits & ~magnitudeMask) ? bits - 1 : bits + 1);
                    else
                        return std::bit_cast<Real>(bits - 1);
                }
            }
        }
#endif
        return std::nextafter(value, Increasing ? std::numeric_limits<Real>::infinity() : Real{0});
    }
};
} // namespace rgn::framework_detail
