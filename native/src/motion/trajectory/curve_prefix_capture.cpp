#include <rgn/framework/math/detail/binary64_interval.h>
#include <rgn/motion/trajectory/arc_location.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_state.h>
#include <rgn/motion/trajectory/position_sampling.h>
#include <rgn/motion/trajectory/prefix_capture.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace rgn::trajectory_detail {
namespace {
using framework_detail::interval_detail::Interval;
using Controls = std::array<Interval, 4>;

Interval mix(Interval a, Interval b, Interval t) noexcept {
    return a * (Interval::point(1) - t) + b * t;
}

Controls restrictedControls(Controls c, float parameter) noexcept {
    const auto t = Interval::point(double(parameter));
    const auto ab = mix(c[0], c[1], t), bc = mix(c[1], c[2], t), cd = mix(c[2], c[3], t);
    const auto abc = mix(ab, bc, t), bcd = mix(bc, cd, t);
    return {mix(abc, bcd, t), bcd, cd, c[3]};
}

Controls componentControls(float start,
                           float finish,
                           float incoming,
                           float outgoing,
                           float parameter,
                           float observed,
                           bool linear) noexcept {
    // evaluate() first rounds finish-start to binary32. Bound that exact local
    // polynomial, rather than substituting a differently rounded world formula.
    const float displacement = finish - start;
    if (!std::isfinite(displacement) || !std::isfinite(incoming) || !std::isfinite(outgoing))
        return {};
    const auto a = Interval::point(double(start)), d = Interval::point(double(displacement));
    const auto m0 = Interval::point(double(incoming)), m1 = Interval::point(double(outgoing));
    const auto three = Interval::point(3); // Cubic Hermite/Bezier identity, not a setting.
    Controls controls{a, a + m0 / three, a + d - m1 / three, a + d};
    if (linear)
        controls = {a, a + d / three, a + d * Interval::point(2) / three, a + d};
    controls = restrictedControls(controls, parameter);

    // A contribution to evaluate() passes through at most eight rounding sites:
    // t^2/t^3, Hermite coefficient construction, product and the three vector sums.
    // Absolute monomial weights are 5 for -2t^3+3t^2, 4 for t^3-2t^2+t and 2 for
    // t^3-t^2, on [0,1]. gamma_8 encloses relative scalar error, using epsilon
    // (conservatively twice nearest unit roundoff). For gradual underflow add
    // an absolute allowance: at most 16 rounded operations in evaluate() after
    // the fixed binary32 displacement, coefficient paths amplify error by less
    // than 8 (the largest absolute monomial sum is 5), and subsequent rounding
    // propagation is below 2. Multiplication by a tangent/displacement is
    // enclosed explicitly, including when it exceeds one. These structural
    // bounds constrain proof error; they never enlarge the user's radius.
    constexpr double roundingDepth = 8;
    constexpr double subnormalSites = 16 * 8 * 2;
    const auto neps =
        Interval::point(roundingDepth * double(std::numeric_limits<float>::epsilon()));
    const auto gamma = neps / (Interval::point(1) - neps);
    const auto magnitude = Interval::point(std::abs(double(start)))
                           + Interval::point(5 * std::abs(double(displacement)))
                           + Interval::point(4 * std::abs(double(incoming)))
                           + Interval::point(2 * std::abs(double(outgoing)));
    const auto safeMagnitude =
        Interval::point(double(std::numeric_limits<float>::max())) / (Interval::point(1) + gamma);
    if (!magnitude.valid() || magnitude.high > safeMagnitude.low)
        return {}; // No certificate for possible binary32 intermediate overflow.
    const auto error =
        gamma * magnitude
        + Interval::point(subnormalSites * double(std::numeric_limits<float>::denorm_min()))
              * (Interval::point(1) + Interval::point(std::abs(double(displacement)))
                 + Interval::point(std::abs(double(incoming)))
                 + Interval::point(std::abs(double(outgoing))));
    const Interval inflation{-error.high, error.high};
    for (auto& control : controls)
        control = control + inflation - Interval::point(double(observed));
    return controls;
}

bool insideBall(Vec3 point, Vec3 observed, Interval radiusSquared) noexcept {
    const auto x = Interval::point(double(point.x)) - Interval::point(double(observed.x));
    const auto y = Interval::point(double(point.y)) - Interval::point(double(observed.y));
    const auto z = Interval::point(double(point.z)) - Interval::point(double(observed.z));
    const auto squared = x.squared() + y.squared() + z.squared();
    return squared.valid() && squared.high <= radiusSquared.low;
}

bool contained(const CurveSegment& span,
               float parameter,
               Vec3 observed,
               Interval radiusSquared) noexcept {
    const auto x = componentControls(span.start.x,
                                     span.end.x,
                                     span.startTangent.x,
                                     span.endTangent.x,
                                     parameter,
                                     observed.x,
                                     span.linear);
    const auto y = componentControls(span.start.y,
                                     span.end.y,
                                     span.startTangent.y,
                                     span.endTangent.y,
                                     parameter,
                                     observed.y,
                                     span.linear);
    const auto z = componentControls(span.start.z,
                                     span.end.z,
                                     span.startTangent.z,
                                     span.endTangent.z,
                                     parameter,
                                     observed.z,
                                     span.linear);
    for (std::size_t i = 0; i < x.size(); ++i) {
        const auto squared = x[i].squared() + y[i].squared() + z[i].squared();
        if (!squared.valid() || squared.high > radiusSquared.low)
            return false;
    }
    return true; // A ball is convex: all four enclosed controls enclose the full cubic.
}
} // namespace

std::optional<float> PrefixCapture::cover(const NavigationTrajectory& curve,
                                          Vec3 observed,
                                          float begin,
                                          float required,
                                          float end,
                                          float radius) noexcept {
    if (!std::numeric_limits<float>::is_iec559 || !std::numeric_limits<double>::is_iec559
        || std::fegetround() != FE_TONEAREST || !curve.valid() || !observed.finite()
        || !std::isfinite(begin) || !std::isfinite(required) || !std::isfinite(end)
        || !std::isfinite(radius) || radius <= 0 || begin < 0 || required <= begin || required > end
        || end > curve.length())
        return {};
    const auto r = Interval::point(double(radius));
    const auto radiusSquared = r * r;
    const auto requested = PositionSampling::sample(curve, required);
    if (!requested || !insideBall(*requested, observed, radiusSquared))
        return {};
    const auto& implementation = *curve.implementation_;
    const auto at = locateSample(
        implementation.samples, implementation.segments.size(), implementation.length, begin);
    // K whole/restricted leading spans, A retained arc samples: O((K+1) log A)
    // reads and O(K) fixed-size interval work, O(1) stack/retained storage. K is
    // bounded by the existing projection window/source, not a new work grant.
    // The endpoint test above rejects an uncovered fence before building hulls:
    // a constant-factor guard, not an asymptotic global speedup. No allocation,
    // oracle/callback, source mutation or speculative integration. Projection,
    // actual-step certificates, their allocation and reclamation remain separate.
    for (auto i = at.segment; i < implementation.segments.size(); ++i) {
        const auto last = curve.sampleSpan(i, 1);
        if (!last || last->distance > end || last->distance < begin)
            return {};
        if (i == at.segment && at.parameter == 1)
            continue; // Lower-bound ties name the already consumed preceding span.
        if (!contained(implementation.segments[i],
                       i == at.segment ? at.parameter : 0,
                       observed,
                       radiusSquared))
            return {};
        if (last->distance >= required)
            return last->distance;
    }
    return {};
}
} // namespace rgn::trajectory_detail
