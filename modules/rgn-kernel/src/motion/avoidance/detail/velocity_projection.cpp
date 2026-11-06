// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "velocity_projection.h"
#include <rgn/support/interval_arithmetic.h>
#include <algorithm>
#include <cmath>

namespace rgn::avoidance_detail {
interval_detail::Interval dotBounds(Vec3 a, Vec3 b) noexcept {
    using namespace interval_detail;
    return add(add(mul({a.x, a.x}, {b.x, b.x}), mul({a.y, a.y}, {b.y, b.y})),
               mul({a.z, a.z}, {b.z, b.z}));
}
std::optional<double> upperLength(Vec3 value) noexcept {
    using namespace interval_detail;
    const auto squared = dotBounds(value, value);
    if (!squared.valid())
        return {};
    if (squared.hi == 0)
        return 0;
    // Verify one outward representable step by squaring its lower bound.
    const auto length = up(std::sqrt(squared.hi));
    const auto check = mul({length, length}, {length, length});
    return check.valid() && check.lo >= squared.hi ? std::optional{length} : std::nullopt;
}
bool validVelocityPlane(const AvoidanceVelocityPlane& plane) noexcept {
    const auto length = plane.normal.length();
    return plane.normal.finite() && std::isfinite(length) && length > 0
           && std::isfinite(plane.offset) && std::isfinite(plane.maximumResidual)
           && plane.maximumResidual >= 0;
}
std::optional<bool> certifyVelocityPlane(const AvoidanceVelocityPlane& plane,
                                         Vec3 velocity) noexcept {
    const auto residual =
        interval_detail::translated(dotBounds(plane.normal, velocity), -plane.offset);
    if (!residual.valid())
        return {};
    return residual.lo >= -plane.maximumResidual && residual.hi <= plane.maximumResidual;
}
std::optional<bool> certifyVelocityReach(const VelocityReach& reach, Vec3 velocity) noexcept {
    using namespace interval_detail;
    if (velocity == reach.center || reach.radius == 0)
        return velocity == reach.center;
    const auto squareChange = [](double end, double start) {
        if (end == start)
            return Interval{0, 0};
        const auto delta = translated({end, end}, -start);
        return mul(delta, delta);
    };
    const auto actual =
        add(add(squareChange(velocity.x, reach.center.x), squareChange(velocity.y, reach.center.y)),
            squareChange(velocity.z, reach.center.z));
    const auto cap = add({reach.radius, reach.radius}, {reach.tolerance, reach.tolerance});
    const auto bound = mul({cap.lo, cap.lo}, {cap.lo, cap.lo});
    if (!actual.valid() || !cap.valid() || cap.lo < 0 || !bound.valid())
        return {};
    return actual.hi <= bound.lo;
}
std::optional<bool> certifyVelocitySpeed(Vec3 velocity, double maximumSpeed) noexcept {
    using namespace interval_detail;
    if (!velocity.finite())
        return {};
    if (maximumSpeed == 0)
        return velocity == Vec3{};
    // A single component is its exact norm. In particular, equality on this
    // boundary needs no rounded squared products or sums.
    if (unsigned(velocity.x != 0) + unsigned(velocity.y != 0) + unsigned(velocity.z != 0) <= 1)
        return std::max({std::abs(velocity.x), std::abs(velocity.y), std::abs(velocity.z)})
               <= maximumSpeed;
    const auto actual = dotBounds(velocity, velocity);
    const auto bound = mul({maximumSpeed, maximumSpeed}, {maximumSpeed, maximumSpeed});
    if (!actual.valid() || !bound.valid())
        return {};
    return actual.hi <= bound.lo;
}
namespace {
struct Point2 {
    double x{}, y{};
    bool finite() const noexcept {
        return std::isfinite(x) && std::isfinite(y);
    }
};
Point2 operator+(Point2 a, Point2 b) {
    return {a.x + b.x, a.y + b.y};
}
Point2 operator-(Point2 a, Point2 b) {
    return {a.x - b.x, a.y - b.y};
}
Point2 operator*(Point2 a, double b) {
    return {a.x * b, a.y * b};
}
double scalar(Point2 a, Point2 b) {
    return a.x * b.x + a.y * b.y;
}
struct Line {
    Point2 normal;
    double offset;
};
struct Ball {
    Vec3 center;
    double radius;
};
struct Face {
    Vec3 center, first, second;
    double radius;
    std::optional<Ball> reach{};
};
Vec3 transverseBasis(Vec3 normal) {
    const Vec3 absolute{std::abs(normal.x), std::abs(normal.y), std::abs(normal.z)};
    return absolute.x <= absolute.y && absolute.x <= absolute.z ? Vec3{1, 0, 0}
           : absolute.y <= absolute.z                           ? Vec3{0, 1, 0}
                                                                : Vec3{0, 0, 1};
}
class Projection {
public:
    Projection(const VelocityProjection& input, WorkBudget& work) : input_(input), work_(work) {}
    ProjectedVelocity run() noexcept {
        const auto before = work_.used();
        const auto velocity = calculate();
        statistics_.work = work_.used() - before;
        return {status_, velocity, statistics_, violation_, squaredSpeed_};
    }

private:
    bool require(bool value, ProjectionStatus error = ProjectionStatus::numericRange) {
        if (!value)
            status_ = error;
        return value;
    }
    bool charge() {
        return require(work_.consume(1), ProjectionStatus::workLimit);
    }
    std::optional<Line> line(std::size_t index, const Face& face) {
        if (!charge())
            return {};
        ++statistics_.lineTests;
        const auto& plane = input_.planes[index];
        Line result{{dot(plane.normal, face.first), dot(plane.normal, face.second)},
                    plane.offset - dot(plane.normal, face.center)};
        if (!require(result.normal.finite() && std::isfinite(result.offset)))
            return {};
        return result;
    }
    std::optional<double> extent(double radius, double distance) {
        if (!require(std::isfinite(distance)))
            return {};
        if (!require(std::abs(distance) <= radius, ProjectionStatus::noCandidate))
            return {};
        if (radius == 0)
            return 0;
        // Stable difference of squares, avoiding radius*radius cancellation/
        // overflow here. O(1) time/local space, fixed dimensions, no allocation.
        // Final interval checks and other finite intermediates remain required.
        const auto ratio = std::abs(distance) / radius;
        const auto result = radius * std::sqrt((1 - ratio) * (1 + ratio));
        return require(std::isfinite(result)) ? std::optional{result} : std::nullopt;
    }
    std::optional<Vec3> clipBall(Vec3 preferred, Ball ball) {
        const auto relative = preferred - ball.center;
        if (!require(relative.finite()))
            return {};
        if (relative.length() <= ball.radius)
            return preferred;
        const auto unit = relative.unit();
        if (!require(bool(unit)))
            return {};
        const auto result = ball.center + *unit * ball.radius;
        return require(result.finite()) ? std::optional{result} : std::nullopt;
    }
    // Fixed two-ball intersection, O(1) arithmetic and local storage.
    // If neither individual projection is feasible, the optimum lies
    // on both boundaries. Their intersection is a circle (two points
    // in the planar section); select its closest point to the preference.
    // Final interval certification, rather than these rounded calculations,
    // decides whether the reconstructed velocity can be published.
    std::optional<Vec3> lens(Vec3 preferred, Ball first, Ball second, bool planar) {
        if (!charge())
            return {};
        const auto onFirst = clipBall(preferred, first);
        if (!onFirst)
            return {};
        if ((*onFirst - second.center).length() <= second.radius)
            return onFirst;
        const auto onSecond = clipBall(preferred, second);
        if (!onSecond)
            return {};
        if ((*onSecond - first.center).length() <= first.radius)
            return onSecond;

        const auto delta = second.center - first.center;
        const auto distance = delta.length();
        if (!require(std::isfinite(distance) && distance > 0))
            return {};
        if (!require(distance - first.radius <= second.radius, ProjectionStatus::noCandidate))
            return {};
        const auto difference = first.radius - second.radius;
        if (!require(std::abs(difference) <= distance))
            return {};
        // Factor (r0^2-r1^2)/d and halve the radii before summing. The
        // distance and radius ratios stay bounded for intersecting balls.
        const auto along =
            distance * .5 + (first.radius * .5 + second.radius * .5) * (difference / distance);
        const auto radius = extent(first.radius, along);
        if (!radius)
            return {};
        const auto axis = delta / distance;
        const auto center = first.center + axis * along;
        const auto relative = preferred - center;
        const auto tangent = cross(axis, cross(relative, axis));
        if (!require(center.finite() && tangent.finite()))
            return {};
        if (*radius == 0)
            return center;
        const auto direction =
            tangent == Vec3{}
                ? (planar ? Vec3{-axis.y, axis.x, 0} : cross(axis, transverseBasis(axis))).unit()
                : tangent.unit();
        if (!require(bool(direction)))
            return {};
        const auto result = center + *direction * *radius;
        return require(result.finite()) ? std::optional{result} : std::nullopt;
    }
    std::optional<Point2>
    segment(std::size_t index, Line boundary, const Face& face, Point2 preferred) {
        if (!charge())
            return {};
        ++statistics_.lineSolves;
        const auto length = std::hypot(boundary.normal.x, boundary.normal.y);
        if (!require(length > 0 && std::isfinite(length), ProjectionStatus::noCandidate))
            return {};
        const Point2 normal{boundary.normal.x / length, boundary.normal.y / length};
        const auto distance = boundary.offset / length;
        const auto half = extent(face.radius, distance);
        if (!half)
            return {};
        const auto center = normal * distance;
        const Point2 direction{-normal.y, normal.x};
        auto lower = -*half, upper = *half;
        if (face.reach) {
            if (!charge())
                return {};
            const Point2 reachCenter{face.reach->center.x, face.reach->center.y};
            const auto reachHalf =
                extent(face.reach->radius, distance - scalar(normal, reachCenter));
            if (!reachHalf)
                return {};
            const auto middle = scalar(direction, reachCenter);
            const auto start = middle - *reachHalf, end = middle + *reachHalf;
            if (!require(std::isfinite(start) && std::isfinite(end)))
                return {};
            lower = std::max(lower, start);
            upper = std::min(upper, end);
            if (!require(lower <= upper, ProjectionStatus::noCandidate))
                return {};
        }
        for (std::size_t previous = 0; previous < index; ++previous) {
            const auto constraint = line(previous, face);
            if (!constraint)
                return {};
            const auto denominator = scalar(constraint->normal, direction);
            const auto numerator = constraint->offset - scalar(constraint->normal, center);
            if (!require(std::isfinite(denominator) && std::isfinite(numerator)))
                return {};
            if (denominator == 0) {
                if (!require(numerator >= 0, ProjectionStatus::noCandidate))
                    return {};
            } else {
                const auto bound = numerator / denominator;
                if (!require(std::isfinite(bound)))
                    return {};
                if (denominator > 0)
                    upper = std::min(upper, bound);
                else
                    lower = std::max(lower, bound);
                if (!require(lower <= upper, ProjectionStatus::noCandidate))
                    return {};
            }
        }
        const auto position = scalar(preferred - center, direction);
        const auto result = center + direction * std::clamp(position, lower, upper);
        return require(std::isfinite(position) && result.finite()) ? std::optional{result}
                                                                   : std::nullopt;
    }
    std::optional<Vec3> disk(Vec3 coefficients, double offset, std::size_t count) {
        if (!charge())
            return {};
        ++statistics_.planeSolves;
        const auto normal = coefficients.unit();
        const auto distance = offset / coefficients.length();
        const auto radius = extent(input_.maximumSpeed, distance);
        if (!require(bool(normal)) || !radius)
            return {};
        // Choose the least aligned coordinate basis, a structural tie rule, not
        // a behavioral steering preference. The resulting frame is call-local.
        const auto first = cross(*normal, transverseBasis(*normal)).unit();
        if (!require(bool(first)))
            return {};
        Face frame{*normal * distance, *first, cross(*normal, *first), *radius};
        const auto relative = input_.preferred - frame.center;
        const Point2 preferred{dot(relative, frame.first), dot(relative, frame.second)};
        if (!require(preferred.finite()))
            return {};
        auto point = preferred;
        if (input_.reach) {
            const auto reachOffset = input_.reach->center - frame.center;
            const auto reachRadius = extent(input_.reach->radius, dot(*normal, reachOffset));
            if (!reachRadius)
                return {};
            frame.reach = Ball{{dot(reachOffset, frame.first), dot(reachOffset, frame.second), 0},
                               *reachRadius};
            const auto initial =
                lens({point.x, point.y, 0}, {{}, frame.radius}, *frame.reach, true);
            if (!initial)
                return {};
            point = {initial->x, initial->y};
        } else {
            const auto length = std::hypot(point.x, point.y);
            if (length > frame.radius) {
                const auto scale = std::max(std::abs(point.x), std::abs(point.y));
                const Point2 scaled{point.x / scale, point.y / scale};
                point = scaled * (frame.radius / std::hypot(scaled.x, scaled.y));
            }
        }
        for (std::size_t previous = 0; previous < count; ++previous) {
            const auto constraint = line(previous, frame);
            if (!constraint)
                return {};
            const auto side = scalar(constraint->normal, point) - constraint->offset;
            if (!require(std::isfinite(side)))
                return {};
            if (side > 0) {
                const auto replacement = segment(previous, *constraint, frame, preferred);
                if (!replacement)
                    return {};
                point = *replacement;
            }
        }
        const auto result = frame.center + frame.first * point.x + frame.second * point.y;
        return require(result.finite()) ? std::optional{result} : std::nullopt;
    }
    bool certify(Vec3 candidate) {
        using namespace interval_detail;
        for (const auto& plane : input_.planes) {
            if (!charge())
                return false;
            ++statistics_.planeTests;
            const auto residual = translated(dotBounds(plane.normal, candidate), -plane.offset);
            if (!require(residual.valid() && residual.hi <= input_.maximumViolation))
                return false;
            violation_ = std::max(violation_, residual.hi);
        }
        if (!charge())
            return false;
        // Use the LOWER bound of the caller's sum before squaring: rounding
        // maximumSpeed+allowance upward must not silently enlarge permission.
        const auto speed = add({input_.maximumSpeed, input_.maximumSpeed},
                               {input_.maximumViolation, input_.maximumViolation});
        const auto actual = dotBounds(candidate, candidate);
        const auto allowed = mul({speed.lo, speed.lo}, {speed.lo, speed.lo});
        if (!require(speed.valid() && speed.lo >= 0 && actual.valid() && allowed.valid()
                     && actual.hi <= allowed.lo))
            return false;
        squaredSpeed_ = actual.hi;
        if (input_.velocityPlane) {
            if (!charge())
                return false;
            const auto planar = certifyVelocityPlane(*input_.velocityPlane, candidate);
            if (!require(planar.value_or(false)))
                return false;
        }
        if (input_.reach) {
            if (!charge()
                || !require(certifyVelocityReach(*input_.reach, candidate).value_or(false)))
                return false;
        }
        return true;
    }
    std::optional<Vec3> calculate() {
        if (!require(
                input_.preferred.finite() && std::isfinite(input_.maximumSpeed)
                    && input_.maximumSpeed >= 0 && std::isfinite(input_.maximumViolation)
                    && input_.maximumViolation >= 0
                    && (!input_.reach
                        || (input_.reach->center.finite() && std::isfinite(input_.reach->radius)
                            && input_.reach->radius >= 0 && std::isfinite(input_.reach->tolerance)
                            && input_.reach->tolerance >= 0))
                    && (!input_.velocityPlane || validVelocityPlane(*input_.velocityPlane)),
                ProjectionStatus::invalidInput)
            || !require(input_.planes.size() <= input_.maximumPlanes, ProjectionStatus::planeLimit))
            return {};
        for (const auto& plane : input_.planes) {
            if (!charge())
                return {};
            const auto length = plane.normal.length();
            if (!require(plane.normal.finite() && std::isfinite(plane.offset)
                             && std::isfinite(length) && length > 0,
                         ProjectionStatus::invalidInput))
                return {};
        }
        if (!charge())
            return {};
        if (input_.reach && input_.reach->radius == 0) {
            const auto fixed = input_.reach->center;
            return certify(fixed) ? std::optional{fixed} : std::nullopt;
        }
        if (input_.velocityPlane) {
            // One disk, N borrowed constraints, up to N segment solves scanning
            // earlier lines: O(N^2) charged work and O(1) scratch at fixed
            // dimension. World-space certification includes all original planes.
            const auto& plane = *input_.velocityPlane;
            const auto result = disk(plane.normal, plane.offset, input_.planes.size());
            return result && certify(*result) ? result : std::nullopt;
        }
        auto result = input_.preferred;
        if (input_.reach) {
            const auto clipped = lens(result,
                                      {{}, input_.maximumSpeed},
                                      {input_.reach->center, input_.reach->radius},
                                      false);
            if (!clipped)
                return {};
            result = *clipped;
        } else if (result.length() > input_.maximumSpeed) {
            const auto unit = result.unit();
            if (!require(bool(unit)))
                return {};
            result = *unit * input_.maximumSpeed;
        }
        // N borrowed planes, deterministic order. Dimension reduction scans
        // previous planes, then previous lines: worst O(N^3) time, O(1) local
        // space at fixed dimension, zero heap/retained state. No expected-linear
        // claim without random order. Validation/certification add O(N); every
        // scan/solve/transform consumes cumulative work. Input storage excluded.
        for (std::size_t index = 0; index < input_.planes.size(); ++index) {
            if (!charge())
                return {};
            ++statistics_.planeTests;
            const auto& plane = input_.planes[index];
            const auto value = dot(plane.normal, result);
            if (!require(std::isfinite(value)))
                return {};
            if (value > plane.offset) {
                const auto replacement = disk(plane.normal, plane.offset, index);
                if (!replacement)
                    return {};
                result = *replacement;
            }
        }
        return certify(result) ? std::optional{result} : std::nullopt;
    }
    const VelocityProjection& input_;
    WorkBudget& work_;
    ProjectionStatus status_{ProjectionStatus::candidate};
    ProjectionStatistics statistics_;
    double violation_{}, squaredSpeed_{};
};
} // namespace
ProjectedVelocity projectVelocity(const VelocityProjection& input, WorkBudget& work) noexcept {
    return Projection(input, work).run();
}
} // namespace rgn::avoidance_detail
