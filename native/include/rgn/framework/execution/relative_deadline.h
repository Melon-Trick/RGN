#pragma once
#include <chrono>
#include <cmath>
#include <limits>
#include <optional>
#include <type_traits>

namespace rgn::execution_detail {
/// Pure conversion of a finite positive duration at a supplied monotonic origin.
/// Reject unrepresentable intervals and the disabled max sentinel; no clock read,
/// allocation or wrapping arithmetic. Sub-tick durations expire at the origin.
[[nodiscard]] inline std::optional<std::chrono::steady_clock::time_point>
relativeDeadline(double seconds, std::chrono::steady_clock::time_point now) noexcept {
    using Clock = std::chrono::steady_clock;
    using Rep = Clock::duration::rep;
    static_assert(std::is_integral_v<Rep>, "native monotonic deadlines use integral ticks");
    if (!std::isfinite(seconds) || seconds <= 0)
        return std::nullopt;
    const auto ticks = std::chrono::duration<long double, Clock::period>(
                           std::chrono::duration<long double>(seconds))
                           .count();
    const auto maximum = std::numeric_limits<Rep>::max();
    // Strict conversion boundary also works when long double has only binary64
    // precision and its representation of the largest integer rounds upward.
    if (!std::isfinite(ticks) || ticks >= static_cast<long double>(maximum))
        return std::nullopt;
    const auto interval = static_cast<Rep>(ticks);
    const auto origin = now.time_since_epoch().count();
    // Integer subtraction is exact and safe for nonnegative intervals. A
    // floating difference of large epochs can overestimate remaining ticks.
    if (origin >= maximum - interval)
        return std::nullopt;
    return Clock::time_point(Clock::duration(origin + interval));
}
} // namespace rgn::execution_detail
