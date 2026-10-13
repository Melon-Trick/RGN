#pragma once
#include <rgn/framework/math/normal_float_neighbor.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace rgn::coordination_detail {
// Conservative spatial rejection only. Six diagonal projections complement the Cartesian
// box; all packed bounds round outwards. Accepted overlaps still use the continuous oracle.
struct ReservationSpatialBounds {
    Aabb cartesian, positive, negative;
    static Aabb box(Vec3 a, Vec3 b) {
        return {{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)},
                {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}};
    }
    static Aabb join(Aabb a, Aabb b) {
        return {box(a.min, b.min).min, box(a.max, b.max).max};
    }
    static Aabb projected(Vec3 point, bool positive) {
        const auto interval = [](double value) {
            const auto packed = static_cast<float>(
                std::clamp(value,
                           -static_cast<double>(std::numeric_limits<float>::max()),
                           static_cast<double>(std::numeric_limits<float>::max())));
            return std::pair{std::nextafter(packed, -std::numeric_limits<float>::infinity()),
                             std::nextafter(packed, std::numeric_limits<float>::infinity())};
        };
        const double sign = positive ? 1. : -1.;
        const auto x = interval(static_cast<double>(point.x) + sign * static_cast<double>(point.y));
        const auto y = interval(static_cast<double>(point.y) + sign * static_cast<double>(point.z));
        const auto z = interval(static_cast<double>(point.z) + sign * static_cast<double>(point.x));
        return {{x.first, y.first, z.first}, {x.second, y.second, z.second}};
    }
    static ReservationSpatialBounds segment(Vec3 a, Vec3 b) {
        return {box(a, b),
                join(projected(a, true), projected(b, true)),
                join(projected(a, false), projected(b, false))};
    }
    static ReservationSpatialBounds join(ReservationSpatialBounds a, ReservationSpatialBounds b) {
        return {join(a.cartesian, b.cartesian),
                join(a.positive, b.positive),
                join(a.negative, b.negative)};
    }
    // Lower bound on squared distance between Cartesian interval products.
    // Each subtraction/product/sum rounds toward zero; no rejection alone.
    static double squaredGap(Aabb a, Aabb b) {
        const auto gap = [](float firstLow, float firstHigh, float secondLow, float secondHigh) {
            return std::max(0.,
                            framework_detail::NormalFloatNeighbor::towardZero(std::max(
                                static_cast<double>(firstLow) - static_cast<double>(secondHigh),
                                static_cast<double>(secondLow) - static_cast<double>(firstHigh))));
        };
        const double x = gap(a.min.x, a.max.x, b.min.x, b.max.x);
        const double y = gap(a.min.y, a.max.y, b.min.y, b.max.y);
        const double z = gap(a.min.z, a.max.z, b.min.z, b.max.z);
        double squared = 0;
        for (double value : {x, y, z})
            squared = framework_detail::NormalFloatNeighbor::towardZero(
                squared + framework_detail::NormalFloatNeighbor::towardZero(value * value));
        return squared;
    }
    static bool disjoint(Aabb a, Aabb b, double radius) {
        return squaredGap(a, b)
               > framework_detail::NormalFloatNeighbor::towardPositiveInfinity(radius * radius);
    }
    static bool
    jointlyDisjoint(ReservationSpatialBounds a, ReservationSpatialBounds b, double radius) {
        // For v=(x,y,z), positive projections have squared norm
        // |v|^2+(x+y+z)^2 <= 4|v|^2; negative projections have squared norm
        // 3|v|^2-(x+y+z)^2 <= 3|v|^2. Rounded gap distances therefore reject
        // only definite separation at the outward-rounded projected radii.
        const double positiveRadius =
            framework_detail::NormalFloatNeighbor::towardPositiveInfinity(radius * 2.);
        const double negativeRadius = framework_detail::NormalFloatNeighbor::towardPositiveInfinity(
            radius * std::nextafter(std::sqrt(3.), std::numeric_limits<double>::infinity()));
        const auto positive = squaredGap(a.positive, b.positive);
        // P=(x+y,y+z,z+x), N=(x-y,y-z,z-x) satisfy
        // |P(v)|^2+|N(v)|^2=4|v|^2. Every interval gap is <= the
        // corresponding absolute projection of any actual displacement.
        // Both independent norm bounds remain; the joined certificate adds
        // no payload. Its sum rounds down, squared outward radius rounds up.
        const auto threshold = framework_detail::NormalFloatNeighbor::towardPositiveInfinity(
            positiveRadius * positiveRadius);
        if (positive > threshold)
            return true;
        const auto negative = squaredGap(a.negative, b.negative);
        return negative > framework_detail::NormalFloatNeighbor::towardPositiveInfinity(
                   negativeRadius * negativeRadius)
               || framework_detail::NormalFloatNeighbor::towardZero(positive + negative)
                      > threshold;
    }
    static bool disjoint(ReservationSpatialBounds a, ReservationSpatialBounds b, double radius) {
        if (disjoint(a.cartesian, b.cartesian, radius))
            return true;
        const double projectedRadius =
            framework_detail::NormalFloatNeighbor::towardPositiveInfinity(
                radius * std::nextafter(std::sqrt(2.), std::numeric_limits<double>::infinity()));
        const auto separated = [projectedRadius](Aabb first, Aabb second) {
            const auto greater = [projectedRadius](float low, float high) {
                return static_cast<double>(low)
                       > framework_detail::NormalFloatNeighbor::towardPositiveInfinity(
                           static_cast<double>(high) + projectedRadius);
            };
            return greater(first.min.x, second.max.x) || greater(second.min.x, first.max.x)
                   || greater(first.min.y, second.max.y) || greater(second.min.y, first.max.y)
                   || greater(first.min.z, second.max.z) || greater(second.min.z, first.max.z);
        };
        return separated(a.positive, b.positive) || separated(a.negative, b.negative)
               || jointlyDisjoint(a, b, radius);
    }
};
} // namespace rgn::coordination_detail
