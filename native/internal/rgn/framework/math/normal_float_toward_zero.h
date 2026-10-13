#pragma once
#include <bit>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>

namespace rgn::framework_detail {
// Pure adjacent-value contract, equivalent to nextafter(value, positive zero).
// Interior binary64 normals step by one magnitude bit without arithmetic, flags
// or errno changes. Both signs retain their sign. Zeros (including -0), normal
// to subnormal transitions, subnormals, infinities and NaNs use the host library.
// Layout is checked at compile time; other representations and fast-math fall
// back. No allocation, retained state, rounding-mode mutation or configuration.
struct NormalFloatTowardZero {
    template <std::floating_point Real>
    static Real step(Real value) noexcept {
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
                constexpr Word infinity = std::bit_cast<Word>(Limits::infinity());
                const Word bits = std::bit_cast<Word>(value), magnitude = bits & magnitudeMask;
                if (magnitude > smallestNormal && magnitude < infinity)
                    return std::bit_cast<Real>(bits - 1);
            }
        }
#endif
        return std::nextafter(value, Real{0});
    }
};
} // namespace rgn::framework_detail
