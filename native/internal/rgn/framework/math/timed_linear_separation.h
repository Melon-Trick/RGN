#pragma once
#include <array>
#include <optional>

namespace rgn::framework_detail {
struct TimedLinearPoint {
    std::array<double, 3> position;
    double seconds;
};
/// Exact nonnegative sum of two primitive radii. Zero is the additive identity,
/// not a clearance/tolerance setting. Retaining both terms prevents a smaller
/// body from disappearing when their binary64 sum rounds. No retained ownership.
struct LinearRadiusSum {
    double first{}, second{};
    constexpr LinearRadiusSum(double firstValue = 0, double secondValue = 0) noexcept
        : first(firstValue), second(secondValue) {}
    /// Approximation for untrusted proposals/witness times only, never rejection.
    [[nodiscard]] double approximate() const noexcept;
    /// Present only when the real sum has an exact finite binary64 representation.
    [[nodiscard]] std::optional<double> exactScalar() const noexcept;
    /// Conservative broad-phase bound; infinity declines rejection on uncertainty.
    /// O(1) time/local storage, no allocation/callback/rounding-mode mutation.
    [[nodiscard]] double upperBound() const noexcept;
};
/// Sign of the exact real minimum squared distance minus radius squared on the
/// positive overlap of two affine trajectories. Inputs are the primitive finite
/// binary64 values; intermediate interpolated positions and rounded radius sums
/// are not inputs. Both radius components must be finite and nonnegative.
/// -1: interior, 0: tangency, +1: separated. Boundary policy belongs to consumers.
/// No allocation, callbacks, world dependencies, rounding-mode mutation or
/// retained state. Invalid/nonfinite inputs, negative radius or empty overlap
/// return absent. Exact fallback's fixed storage is derived from IEEE/degree
/// bounds, not an admission budget. The result is not a first-contact timestamp.
[[nodiscard]] std::optional<int> compareTimedLinearSeparationExact(const TimedLinearPoint& a,
                                                                   const TimedLinearPoint& b,
                                                                   const TimedLinearPoint& c,
                                                                   const TimedLinearPoint& d,
                                                                   LinearRadiusSum radius) noexcept;
/// Same comparison, with a certified outward-interval filter before exact
/// arithmetic. Uncertain/unsupported floating evaluation never decides a sign.
[[nodiscard]] std::optional<int> compareTimedLinearSeparation(const TimedLinearPoint& a,
                                                              const TimedLinearPoint& b,
                                                              const TimedLinearPoint& c,
                                                              const TimedLinearPoint& d,
                                                              LinearRadiusSum radius) noexcept;
} // namespace rgn::framework_detail
