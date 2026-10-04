#pragma once

#include <rgn/motion/control/reservation_departure_search_contract.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn::motion_detail {
struct ReservationConservativeDepartureTickSeed {
    [[nodiscard]] std::optional<std::size_t>
    operator()(double threshold, double base, double quantum, std::size_t maximum) const noexcept {
        const double difference = (threshold - base) / quantum;
        if (!std::isfinite(difference) || difference <= 1)
            return 0;
        if (!hasReliableTickGranularity(threshold, base, quantum, maximum))
            return 0;
        // Preserve one tick below the rounded quotient; the shared canonical
        // comparator, including equal-time route order, decides acceptance.
        const double seed = std::floor(difference) - 1;
        if (seed > static_cast<double>(maximum)
            || seed >= static_cast<double>(std::numeric_limits<std::size_t>::max()))
            return std::nullopt;
        const auto first = static_cast<std::size_t>(seed);
        return first > maximum ? std::nullopt : std::optional{first};
    }

private:
    // With exact integer->double ticks, the sum of rounding bounds of the
    // forward arrival and inverse quotient is below 16*epsilon*scale. A full
    // quantum above that bound leaves the one-tick guard conservative. Large
    // clocks, inexact integer ticks or overflow fall back to the charged lazy
    // scan from zero; no approximate seed can discard an equal-time option.
    [[nodiscard]] static bool hasReliableTickGranularity(double threshold,
                                                         double base,
                                                         double quantum,
                                                         std::size_t maximum) noexcept {
        const auto ticks = static_cast<double>(maximum);
        const auto scale =
            std::max({std::abs(threshold), std::abs(base), ticks * quantum, quantum});
        return std::isfinite(scale)
               && ticks < std::ldexp(1., std::numeric_limits<double>::digits - 1)
               && quantum > 16 * std::numeric_limits<double>::epsilon() * scale;
    }
};
static_assert(ReservationDepartureTickSeed<ReservationConservativeDepartureTickSeed>);
} // namespace rgn::motion_detail
