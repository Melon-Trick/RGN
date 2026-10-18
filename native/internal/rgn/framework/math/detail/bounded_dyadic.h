#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace rgn::framework_detail::dyadic_detail {
struct UnsupportedArithmetic {};

// Timed separation's division-free DAG has degree <= 12 and < 2^20 expanded
// monomials. Binary64 factors have powers >= -1074 and magnitudes < 2^1024.
// 12*(1024+1074)+20 = 25196 bits enclose every intermediate signed magnitude.
// One additional word permits a temporary multiplication/shift carry. This is
// an IEEE/degree invariant, not a user work or tolerance setting.
// Each scaled relative coordinate expands to 16 terms; its endpoint difference
// to 32. A cross coordinate has 512 terms, its squared norm 786432. The radius
// term for two primitive radii contributes 64*3*32^2=196608: the total 983040
// is below 2^20. A scalar radius is the second term zero. Lower-degree dot
// products are smaller. These absolute term bounds do not assume cancellation.
inline constexpr std::size_t wordBits = 32;
inline constexpr std::size_t coefficientBits = 12 * (1024 + 1074) + 20;
inline constexpr std::size_t wordCapacity = (coefficientBits + wordBits - 1) / wordBits + 1;

template <std::size_t Capacity>
class Magnitude {
public:
    Magnitude() noexcept = default;
    explicit Magnitude(std::uint64_t value) noexcept {
        if (value) {
            words_[0] = static_cast<std::uint32_t>(value);
            words_[1] = static_cast<std::uint32_t>(value >> wordBits);
            used_ = words_[1] ? 2 : 1;
        }
    }
    // Only initialized words are values. Copying the unused array tail would
    // read indeterminate integers and turn a bounded exact fallback into UB.
    Magnitude(const Magnitude& other) noexcept : used_(other.used_) {
        std::copy_n(other.words_.begin(), used_, words_.begin());
    }
    Magnitude& operator=(const Magnitude& other) noexcept {
        if (this != &other) {
            used_ = other.used_;
            std::copy_n(other.words_.begin(), used_, words_.begin());
        }
        return *this;
    }
    Magnitude(Magnitude&& other) noexcept : used_(other.used_) {
        std::copy_n(other.words_.begin(), used_, words_.begin());
    }
    Magnitude& operator=(Magnitude&& other) noexcept {
        return *this = static_cast<const Magnitude&>(other);
    }
    ~Magnitude() = default;
    [[nodiscard]] bool zero() const noexcept {
        return used_ == 0;
    }
    [[nodiscard]] static int compare(const Magnitude& a, const Magnitude& b) noexcept {
        if (a.used_ != b.used_)
            return a.used_ < b.used_ ? -1 : 1;
        for (std::size_t i = a.used_; i != 0; --i)
            if (a.words_[i - 1] != b.words_[i - 1])
                return a.words_[i - 1] < b.words_[i - 1] ? -1 : 1;
        return 0;
    }
    [[nodiscard]] Magnitude shifted(int bits) const {
        if (zero())
            return {};
        const auto whole = static_cast<std::size_t>(bits) / wordBits;
        const auto part = static_cast<unsigned>(bits) % wordBits;
        Magnitude out;
        out.used_ = used_ + whole + (part ? 1U : 0U);
        check(out.used_);
        std::fill_n(out.words_.begin(), out.used_, 0);
        std::uint64_t carry{};
        for (std::size_t i = 0; i < used_; ++i) {
            const auto value = (static_cast<std::uint64_t>(words_[i]) << part) | carry;
            out.words_[i + whole] = static_cast<std::uint32_t>(value);
            carry = value >> wordBits;
        }
        if (part)
            out.words_[used_ + whole] = static_cast<std::uint32_t>(carry);
        out.trim();
        return out;
    }
    int normalize() noexcept {
        if (zero())
            return 0;
        std::size_t whole{};
        while (words_[whole] == 0)
            ++whole;
        const auto part = static_cast<unsigned>(std::countr_zero(words_[whole]));
        const auto count = used_ - whole;
        for (std::size_t i = 0; i < count; ++i) {
            std::uint64_t value = static_cast<std::uint64_t>(words_[i + whole]) >> part;
            if (part && i + whole + 1 < used_)
                value |= static_cast<std::uint64_t>(words_[i + whole + 1]) << (wordBits - part);
            words_[i] = static_cast<std::uint32_t>(value);
        }
        used_ = count;
        trim();
        return static_cast<int>(whole * wordBits + part);
    }
    [[nodiscard]] static Magnitude add(const Magnitude& a, const Magnitude& b) {
        Magnitude out;
        out.used_ = std::max(a.used_, b.used_);
        std::uint64_t carry{};
        for (std::size_t i = 0; i < out.used_; ++i) {
            const std::uint64_t value =
                (i < a.used_ ? a.words_[i] : 0ULL) + (i < b.used_ ? b.words_[i] : 0ULL) + carry;
            out.words_[i] = static_cast<std::uint32_t>(value);
            carry = value >> wordBits;
        }
        if (carry) {
            check(out.used_ + 1);
            out.words_[out.used_++] = static_cast<std::uint32_t>(carry);
        }
        return out;
    }
    // Requires a >= b. Every read is in an initialized prefix.
    [[nodiscard]] static Magnitude subtract(const Magnitude& a, const Magnitude& b) noexcept {
        Magnitude out;
        out.used_ = a.used_;
        std::uint64_t borrow{};
        for (std::size_t i = 0; i < a.used_; ++i) {
            const std::uint64_t value = a.words_[i];
            const std::uint64_t other = (i < b.used_ ? b.words_[i] : 0ULL) + borrow;
            out.words_[i] = static_cast<std::uint32_t>(value - other);
            borrow = value < other ? 1U : 0U;
        }
        out.trim();
        return out;
    }
    [[nodiscard]] static Magnitude multiply(const Magnitude& a, const Magnitude& b) {
        if (a.zero() || b.zero())
            return {};
        Magnitude out;
        out.used_ = a.used_ + b.used_;
        check(out.used_);
        std::fill_n(out.words_.begin(), out.used_, 0);
        for (std::size_t i = 0; i < a.used_; ++i) {
            std::uint64_t carry{};
            for (std::size_t j = 0; j < b.used_; ++j) {
                // (2^32-1)^2 + 2*(2^32-1) = 2^64-1: no uint64 overflow.
                const std::uint64_t value = static_cast<std::uint64_t>(a.words_[i]) * b.words_[j]
                                            + out.words_[i + j] + carry;
                out.words_[i + j] = static_cast<std::uint32_t>(value);
                carry = value >> wordBits;
            }
            out.words_[i + b.used_] = static_cast<std::uint32_t>(carry);
        }
        out.trim();
        return out;
    }

private:
    static void check(std::size_t count) {
        if (count > Capacity)
            throw UnsupportedArithmetic{};
    }
    void trim() noexcept {
        while (used_ && words_[used_ - 1] == 0)
            --used_;
    }
    std::array<std::uint32_t, Capacity> words_; // unused tail is never read
    std::size_t used_{};
};

template <std::size_t Capacity>
class Dyadic {
    using Magnitude = dyadic_detail::Magnitude<Capacity>;

public:
    Dyadic() = default;
    explicit Dyadic(double value) {
        static_assert(sizeof(double) == sizeof(std::uint64_t)
                      && std::numeric_limits<double>::is_iec559
                      && std::numeric_limits<double>::digits == 53);
        const auto bits = std::bit_cast<std::uint64_t>(value);
        const auto raw = static_cast<int>((bits >> 52U) & 2047U);
        if (raw == 2047)
            throw UnsupportedArithmetic{};
        const auto mantissa =
            (bits & ((std::uint64_t{1} << 52U) - 1)) | (raw ? std::uint64_t{1} << 52U : 0);
        magnitude_ = Magnitude(mantissa);
        exponent_ = raw ? raw - 1023 - 52 : -1074;
        negative_ = (bits >> 63U) != 0;
        normalize();
    }
    [[nodiscard]] int sign() const noexcept {
        return magnitude_.zero() ? 0 : negative_ ? -1 : 1;
    }
    [[nodiscard]] friend Dyadic operator+(const Dyadic& a, const Dyadic& b) {
        if (a.sign() == 0)
            return b;
        if (b.sign() == 0)
            return a;
        Dyadic out;
        out.exponent_ = std::min(a.exponent_, b.exponent_);
        const auto left = a.magnitude_.shifted(a.exponent_ - out.exponent_);
        const auto right = b.magnitude_.shifted(b.exponent_ - out.exponent_);
        if (a.negative_ == b.negative_) {
            out.magnitude_ = Magnitude::add(left, right);
            out.negative_ = a.negative_;
        } else if (Magnitude::compare(left, right) >= 0) {
            out.magnitude_ = Magnitude::subtract(left, right);
            out.negative_ = a.negative_;
        } else {
            out.magnitude_ = Magnitude::subtract(right, left);
            out.negative_ = b.negative_;
        }
        out.normalize();
        return out;
    }
    [[nodiscard]] friend Dyadic operator-(const Dyadic& a, const Dyadic& b) {
        Dyadic opposite = b;
        opposite.negative_ = !opposite.negative_;
        return a + opposite;
    }
    [[nodiscard]] friend Dyadic operator*(const Dyadic& a, const Dyadic& b) {
        Dyadic out;
        out.magnitude_ = Magnitude::multiply(a.magnitude_, b.magnitude_);
        out.exponent_ = a.exponent_ + b.exponent_;
        out.negative_ = a.negative_ != b.negative_;
        out.normalize();
        return out;
    }

private:
    void normalize() noexcept {
        if (magnitude_.zero()) {
            exponent_ = 0;
            negative_ = false;
        } else {
            exponent_ += magnitude_.normalize();
        }
    }
    Magnitude magnitude_;
    int exponent_{};
    bool negative_{};
};
} // namespace rgn::framework_detail::dyadic_detail
