// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/orca.h"
#include <cmath>

namespace rgn::avoidance_detail {
namespace {
using interval_detail::Interval;
using interval_detail::add;
using interval_detail::mul;
using interval_detail::up;
Interval point(double value) {
    return {value, value};
}
bool nonnegative(double value) {
    return std::isfinite(value) && value >= 0;
}

std::optional<Vec3> lateralTie(Vec3 axis, Vec3 sideAxis) {
    const auto reference = sideAxis.unit();
    if (!reference)
        return {};
    const auto side = cross(*reference, axis);
    if (side != Vec3{})
        return side.unit();
    // Collinear reference has no lateral direction. A least-aligned coordinate
    // axis is a structural tie rule: the choice is identical for axis and -axis.
    const Vec3 absolute{std::abs(axis.x), std::abs(axis.y), std::abs(axis.z)};
    const auto basis = absolute.x <= absolute.y && absolute.x <= absolute.z ? Vec3{1, 0, 0}
                       : absolute.y <= absolute.z                           ? Vec3{0, 1, 0}
                                                                            : Vec3{0, 0, 1};
    return cross(basis, axis).unit();
}

std::optional<Vec3> boundaryNormal(const OrcaPair& pair, Vec3 axis, double distance) {
    // Original ORCA spherical VO geometry: closest boundary lies on the
    // cutoff cap or a tangent cone generator. Compare normalized projections
    // rather than squaring distance/velocity. Fixed 3D, O(1) time/local space;
    // no allocation. Direction selection alone is NOT the safety check.
    const auto relative = pair.selfVelocity - pair.otherVelocity;
    const auto cutoff = pair.displacement / pair.horizon;
    const auto fromCutoff = relative - cutoff;
    const auto sine = pair.combinedRadius / distance;
    const auto length = fromCutoff.length(), axial = dot(fromCutoff, axis);
    if (!relative.finite() || !cutoff.finite() || !fromCutoff.finite() || !std::isfinite(length)
        || !std::isfinite(axial) || !(sine >= 0 && sine < 1))
        return {};
    if (axial < -sine * length)
        return fromCutoff.unit();

    // Double cross keeps the candidate lateral even when subtracting an
    // almost-parallel component would leave an axial rounding residual.
    const auto lateral = cross(axis, cross(relative, axis));
    const auto lateralSpeed = lateral.length();
    if (!std::isfinite(lateralSpeed))
        return {};
    const auto direction = lateralSpeed > pair.perpendicularTolerance
                               ? lateral.unit()
                               : lateralTie(axis, pair.sideAxis);
    if (!direction)
        return {};
    const auto cosine = std::sqrt((1 - sine) * (1 + sine));
    const auto result = *direction * cosine - axis * sine;
    return result.finite() ? std::optional{result} : std::nullopt;
}

std::optional<double> upperLength(Vec3 value) {
    const auto squared = dotBounds(value, value);
    if (!squared.valid() || squared.hi <= 0)
        return {};
    // One outward representable step, then verify; never assume a library
    // sqrt is a certificate or loop/retry if it does not produce one.
    const auto length = up(std::sqrt(squared.hi));
    const auto check = mul(point(length), point(length));
    return check.valid() && check.lo >= squared.hi ? std::optional{length} : std::nullopt;
}

std::optional<double> supportUpper(const OrcaPair& pair, Vec3 outward) {
    const auto length = upperLength(outward);
    if (!length)
        return {};
    const auto numerator =
        add(dotBounds(outward, pair.displacement), mul(point(pair.combinedRadius), point(*length)));
    // For t in (0,T], the sphere p/t + ball(R/t) has support
    // (n.p + R|n|)/t. A nonpositive numerator makes the maximum occur at T.
    // A strictly negative upper bound also proves initial separation,
    // independently of the rounded length used to choose the normal.
    if (!numerator.valid() || numerator.hi >= 0)
        return {};
    const auto quotient = numerator.hi / pair.horizon;
    if (!std::isfinite(quotient))
        return {};
    const auto result = up(quotient);
    return std::isfinite(result) ? std::optional{result} : std::nullopt;
}
} // namespace

OrcaConstraint makeOrcaConstraint(const OrcaPair& pair, WorkBudget& work) noexcept {
    using Status = OrcaConstraintStatus;
    const auto before = work.used();
    const auto finish = [&](Status status, std::optional<VelocityPlane> plane = {}) {
        return OrcaConstraint{status, plane, work.used() - before};
    };
    // Six fixed construction phases for one pair: O(1) work/local memory in
    // 3D, no heap or retained state. Standard math costs are per phase; finding
    // K neighbors and projecting K planes are separately budgeted operations.
    if (!work.consume(1))
        return finish(Status::workLimit);
    if (!pair.displacement.finite() || !pair.selfVelocity.finite() || !pair.otherVelocity.finite()
        || !pair.sideAxis.finite() || pair.sideAxis == Vec3{} || !std::isfinite(pair.combinedRadius)
        || pair.combinedRadius <= 0 || !std::isfinite(pair.horizon) || pair.horizon <= 0
        || !nonnegative(pair.perpendicularTolerance) || !nonnegative(pair.normalInset)
        || !nonnegative(pair.maximumViolation)
        || (pair.responsibility != OrcaResponsibility::reciprocal
            && pair.responsibility != OrcaResponsibility::full))
        return finish(Status::invalidInput);
    if (!work.consume(1))
        return finish(Status::workLimit);
    const auto distance = pair.displacement.length();
    if (!std::isfinite(distance))
        return finish(Status::numericRange);
    if (distance <= pair.combinedRadius)
        return finish(Status::notSeparated);
    const auto axis = pair.displacement / distance;

    if (!work.consume(1))
        return finish(Status::workLimit);
    const auto boundary = boundaryNormal(pair, axis, distance);
    if (!boundary)
        return finish(Status::numericRange);
    // Tilt towards -p, then prove the resulting plane's polar condition.
    // The caller owns this numerical margin; zero does not silently retry.
    const auto outward = *boundary - axis * pair.normalInset;
    if (!outward.finite())
        return finish(Status::numericRange);

    if (!work.consume(1))
        return finish(Status::workLimit);
    const auto support = supportUpper(pair, outward);
    if (!support)
        return finish(Status::numericRange);

    if (!work.consume(1))
        return finish(Status::workLimit);
    const auto other = dotBounds(outward, pair.otherVelocity);
    auto threshold = add(other, point(*support));
    if (pair.responsibility == OrcaResponsibility::reciprocal)
        threshold = mul(point(.5), add(threshold, dotBounds(outward, pair.selfVelocity)));
    if (!threshold.valid())
        return finish(Status::numericRange);

    if (!work.consume(1))
        return finish(Status::workLimit);
    // D55 verifies dot(-n,v) <= offset + allowance. Reserve the allowance
    // in the offset, so an accepted candidate still satisfies n.v >= threshold.
    const auto offset = add(point(-threshold.hi), point(-pair.maximumViolation));
    if (!offset.valid())
        return finish(Status::numericRange);
    return finish(Status::ready, VelocityPlane{outward * -1, offset.lo});
}
} // namespace rgn::avoidance_detail
