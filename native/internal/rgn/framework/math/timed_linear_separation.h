#pragma once
#include <array>
#include <optional>

namespace rgn::framework_detail {
struct TimedLinearPoint {
    std::array<double, 3> position;
    double seconds;
};
/// Sign of the exact real minimum squared distance minus radius squared on the
/// positive overlap of two affine trajectories. Inputs are the primitive finite
/// binary64 values; intermediate interpolated positions are not inputs.
/// -1: interior, 0: tangency, +1: separated. Boundary policy belongs to consumers.
/// No allocation, callbacks, world dependencies, rounding-mode mutation or
/// retained state. Invalid/nonfinite inputs, negative radius or empty overlap
/// return absent. Exact fallback's fixed storage is derived from IEEE/degree
/// bounds, not an admission budget. The result is not a first-contact timestamp.
[[nodiscard]] std::optional<int> compareTimedLinearSeparationExact(const TimedLinearPoint& a,
                                                                   const TimedLinearPoint& b,
                                                                   const TimedLinearPoint& c,
                                                                   const TimedLinearPoint& d,
                                                                   double radius) noexcept;
/// Same comparison, with a certified outward-interval filter before exact
/// arithmetic. Uncertain/unsupported floating evaluation never decides a sign.
[[nodiscard]] std::optional<int> compareTimedLinearSeparation(const TimedLinearPoint& a,
                                                              const TimedLinearPoint& b,
                                                              const TimedLinearPoint& c,
                                                              const TimedLinearPoint& d,
                                                              double radius) noexcept;
} // namespace rgn::framework_detail
