// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "yaw_boxes.h"
#include "body_boxes.h"
#include <algorithm>
#include <numeric>

namespace rgn::studio::simulation {
namespace {
using namespace interval_detail;

Interval negate(Interval interval) noexcept {
    return {-interval.hi, -interval.lo};
}

Interval scaled(Interval value, Interval factor) noexcept {
    if (factor.lo == 1 && factor.hi == 1)
        return value;
    if (factor.lo == -1 && factor.hi == -1)
        return negate(value);
    return mul(value, factor);
}

struct Heading {
    Interval cosine, sine;
};

Heading heading(double parameter) noexcept {
    if (parameter == 0)
        return {{1, 1}, {0, 0}};
    if (parameter == -1 || parameter == 1)
        return {{0, 0}, {parameter, parameter}};
    const Interval one{1, 1}, p{parameter, parameter};
    const auto square = mul(p, p);
    const auto divisor = add(one, square);
    const Interval inverse{down(1 / divisor.hi), up(1 / divisor.lo)};
    return {mul(add(one, negate(square)), inverse), mul(mul({2, 2}, p), inverse)};
}
}

std::optional<YawRange>
YawRange::fromCayley(double minimum, double maximum, YawChart chart) noexcept {
    if (!(minimum >= -1 && minimum <= maximum && maximum <= 1)
        || (chart != YawChart::direct && chart != YawChart::opposite))
        return {};
    // On this chart sin is monotone and cos reaches its only maximum at
    // zero. Two outward endpoint evaluations suffice, O(1) time/scratch.
    const auto first = heading(minimum), last = heading(maximum);
    const Interval cosine{
        std::max(0., std::min(first.cosine.lo, last.cosine.lo)),
        minimum <= 0 && maximum >= 0 ? 1 : std::min(1., std::max(first.cosine.hi, last.cosine.hi))};
    const Interval sine{std::max(-1., first.sine.lo), std::min(1., last.sine.hi)};
    return chart == YawChart::opposite ? YawRange(negate(cosine), negate(sine))
                                       : YawRange(cosine, sine);
}

std::optional<Aabb> YawRange::rotated(const Aabb& part) const noexcept {
    const auto low = part.minimum(), high = part.maximum();
    const Interval x{low.x, high.x}, z{low.z, high.z};
    const auto projectedX = add(scaled(x, cosine_), scaled(z, sine_));
    const auto projectedZ = add(scaled(x, negate(sine_)), scaled(z, cosine_));
    if (!projectedX.valid() || !projectedZ.valid())
        return {};
    return Aabb::fromCorners({projectedX.lo, low.y, projectedZ.lo},
                             {projectedX.hi, high.y, projectedZ.hi});
}

std::optional<YawHeading> YawRange::displayHeading(double parameter, YawChart chart) noexcept {
    const auto pose = fromCayley(parameter, parameter, chart);
    if (!pose)
        return {};
    return YawHeading{std::midpoint(pose->cosine_.lo, pose->cosine_.hi),
                      std::midpoint(pose->sine_.lo, pose->sine_.hi)};
}

std::optional<Aabb> YawRange::outer(const Aabb& reference, const Aabb& part) const noexcept {
    const auto projected = rotated(part);
    return projected ? outerBodyBox(reference, *projected) : std::nullopt;
}

std::optional<Aabb> YawRange::inner(const Aabb& reference, const Aabb& part) const noexcept {
    if ((zero(sine_) && cosine_.lo == cosine_.hi && std::abs(cosine_.lo) == 1)
        || (zero(cosine_) && sine_.lo == sine_.hi && std::abs(sine_.lo) == 1)) {
        const auto projected = rotated(part);
        return projected ? innerBodyBox(reference, *projected) : std::nullopt;
    }
    // A sphere about the part's center is inside the box at every yaw.
    // An axis-aligned cube with half that radius is inside the sphere
    // (3/4 <= 1). Intersect its uncertain placements for a witness.
    // O(1) work/scratch per part; this need not witness every collision.
    const auto center = part.center(), low = part.minimum(), high = part.maximum();
    using body_detail::sumBounds;
    const auto radius = std::min({sumBounds(center.x, -low.x).lo,
                                  sumBounds(center.y, -low.y).lo,
                                  sumBounds(center.z, -low.z).lo,
                                  sumBounds(high.x, -center.x).lo,
                                  sumBounds(high.y, -center.y).lo,
                                  sumBounds(high.z, -center.z).lo});
    if (!(radius >= 0) || !std::isfinite(radius))
        return {};
    const auto side = std::max(0., mul({radius, radius}, {.5, .5}).lo);
    const auto centerBox = Aabb::fromCorners(center, center);
    const auto cube = Aabb::fromCorners({-side, -side, -side}, {side, side, side});
    const auto placement = centerBox ? outer(reference, *centerBox) : std::nullopt;
    return placement && cube ? innerBodyBox(*placement, *cube) : std::nullopt;
}
}
