#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>

namespace rgn::framework_detail::interval_detail {
/// Outward binary64 enclosure, under nearest rounding and gradual subnormals.
/// Operations may raise floating status flags but never change rounding mode.
/// An invalid range certifies nothing. No error tolerance or input is retained.
struct Interval {
    double low{1}, high{-1};
    static Interval point(double value) noexcept {
        return {value, value};
    }
    bool valid() const noexcept {
        return low <= high;
    }
    bool zero() const noexcept {
        return low == 0 && high == 0;
    }
    static Interval enclose(double low, double high) noexcept {
        if (std::isnan(low) || std::isnan(high))
            return {};
        return {std::nextafter(low, -std::numeric_limits<double>::infinity()),
                std::nextafter(high, std::numeric_limits<double>::infinity())};
    }
    std::optional<int> sign() const noexcept {
        if (!valid())
            return std::nullopt;
        if (low > 0)
            return 1;
        if (high < 0)
            return -1;
        if (zero())
            return 0;
        return std::nullopt;
    }
    friend Interval operator+(Interval a, Interval b) noexcept {
        if (!a.valid() || !b.valid())
            return {};
        if (a.zero())
            return b;
        if (b.zero())
            return a;
        return enclose(a.low + b.low, a.high + b.high);
    }
    friend Interval operator-(Interval a, Interval b) noexcept {
        if (!a.valid() || !b.valid())
            return {};
        if (b.zero())
            return a;
        if (a.low == a.high && b.low == b.high && a.low == b.low)
            return point(0);
        return enclose(a.low - b.high, a.high - b.low);
    }
    friend Interval operator*(Interval a, Interval b) noexcept {
        if (!a.valid() || !b.valid())
            return {};
        if (a.zero() || b.zero())
            return point(0);
        const std::array values{a.low * b.low, a.low * b.high, a.high * b.low, a.high * b.high};
        if (std::ranges::any_of(values, [](double value) { return std::isnan(value); }))
            return {};
        return enclose(*std::ranges::min_element(values), *std::ranges::max_element(values));
    }
    friend Interval operator/(Interval a, Interval positive) noexcept {
        if (!a.valid() || !positive.valid() || positive.low <= 0)
            return {};
        if (a.zero())
            return point(0);
        const std::array values{a.low / positive.low,
                                a.low / positive.high,
                                a.high / positive.low,
                                a.high / positive.high};
        if (std::ranges::any_of(values, [](double value) { return std::isnan(value); }))
            return {};
        return enclose(*std::ranges::min_element(values), *std::ranges::max_element(values));
    }
    Interval squared() const noexcept {
        if (!valid())
            return {};
        if (zero())
            return point(0);
        const double first = low * low, last = high * high;
        auto out =
            enclose(low <= 0 && high >= 0 ? 0 : std::min(first, last), std::max(first, last));
        out.low = std::max(0., out.low);
        return out;
    }
};
} // namespace rgn::framework_detail::interval_detail
