#include <rgn/framework/math/binary32_affine_rounding.h>
#include <rgn/framework/math/detail/bounded_dyadic.h>

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
namespace rgn::framework_detail {
namespace {
static_assert(std::numeric_limits<float>::is_iec559 && sizeof(float) == sizeof(std::uint32_t)
              && std::numeric_limits<float>::digits == 24);
constexpr auto fractionBits = std::numeric_limits<float>::digits - 1;
constexpr auto exponentBits = std::numeric_limits<std::uint32_t>::digits - fractionBits - 1;
constexpr auto exponentMask = (std::uint32_t{1} << exponentBits) - 1;
constexpr auto fractionMask = (std::uint32_t{1} << fractionBits) - 1;
constexpr auto exponentBias = std::numeric_limits<float>::max_exponent - 1;
constexpr auto minimumPower =
    std::numeric_limits<float>::min_exponent - std::numeric_limits<float>::digits;
// Binary32 scalars are multiples of2^-149, magnitude<2^128. The only degree2
// product has power>=-298 and magnitude<2^256. The bounded sum/difference DAG
// needs <2^259 at that common power: 558 coefficient bits cover every sign,
// The addition bound has magnitude<=2^103 and at most53 binary64 bits,
// hence power>=-202 even at the lower endpoint2^-150, above product power-298.
// One spare word covers temporary multiply/shift carry in the shared engine.
// With W=19 fixed by IEEE format, copies/aligned sums cost O(W), and multiplying
// two24-bit significands is O(1) word work. Scratch O(W), retained memory O(1)
// (none), with no heap/callback/reclamation costs. This exact fallback repairs
// the rounded-double comparison, not an asymptotic speedup or extra tolerance.
constexpr std::size_t coefficientBits =
    2 * (std::numeric_limits<float>::max_exponent - minimumPower) + 4;
constexpr std::size_t words =
    (coefficientBits + dyadic_detail::wordBits - 1) / dyadic_detail::wordBits + 1;
using Exact = dyadic_detail::Dyadic<words>;
constexpr double minimumAdditionBound = 0x1p-150; // Half the smallest binary32 spacing.
constexpr double maximumAdditionBound = 0x1p103;  // Half the largest finite binary32 spacing.
bool finite(std::uint32_t bits) noexcept {
    return ((bits >> fractionBits) & exponentMask) != exponentMask;
}
Exact value(std::uint32_t bits) {
    const auto exponent = (bits >> fractionBits) & exponentMask;
    const auto mantissa = (bits & fractionMask) | (exponent ? std::uint32_t{1} << fractionBits : 0);
    const int power =
        exponent ? static_cast<int>(exponent) - exponentBias - fractionBits : minimumPower;
    // Integer->double is exact (<=24 bits); ldexp scales it exactly into the
    // normal binary64 range (or zero). No float conversion flushes a subnormal.
    const double decoded = std::ldexp(static_cast<double>(mantissa), power);
    return Exact(bits >> (std::numeric_limits<std::uint32_t>::digits - 1) ? -decoded : decoded);
}
Exact absolute(const Exact& x) {
    return x.sign() < 0 ? Exact{} - x : x;
}
} // namespace
bool withinBinary32AffineRoundingBound(float origin,
                                       float factor,
                                       float multiplier,
                                       float product,
                                       float sum,
                                       double additionBound) noexcept {
    const std::array raw{std::bit_cast<std::uint32_t>(origin),
                         std::bit_cast<std::uint32_t>(factor),
                         std::bit_cast<std::uint32_t>(multiplier),
                         std::bit_cast<std::uint32_t>(product),
                         std::bit_cast<std::uint32_t>(sum)};
    if (!std::isfinite(additionBound) || additionBound < minimumAdditionBound
        || additionBound > maximumAdditionBound)
        return false;
    for (auto bits : raw)
        if (!finite(bits))
            return false;
    try {
        const auto exactProduct = value(raw[1]) * value(raw[2]);
        const auto error = absolute(value(raw[4]) - value(raw[0]) - exactProduct);
        const auto bound = absolute(value(raw[3]) - exactProduct) + Exact(additionBound);
        return (bound - error).sign() >= 0;
    } catch (const dyadic_detail::UnsupportedArithmetic&) {
        return false;
    }
}
} // namespace rgn::framework_detail
