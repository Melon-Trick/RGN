// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/anchor_boundary.h>
#include <rgn/support/interval_arithmetic.h>
#include <cmath>
#include <numeric>
#include <vector>

namespace rgn {
namespace {
using namespace interval_detail;

Interval squaredOffset(double low, double high, double center) {
    if (low == center && high == center)
        return {0, 0};
    const auto offset = translated({low, high}, -center);
    return mul(offset, offset);
}

Interval squaredDistance(Vec3 low, Vec3 high, Vec3 center) {
    return add(add(squaredOffset(low.x, high.x, center.x), squaredOffset(low.y, high.y, center.y)),
               squaredOffset(low.z, high.z, center.z));
}
} // namespace

MovementBodyCheck checkAnchorBoundary(const MovementAnchorBoundary& boundary,
                                      SourceRevision source,
                                      MovementTrajectory& trajectory,
                                      WorkContext& context) {
    const auto finish = [&](MovementStatus status,
                            MovementRefusal refusal = MovementRefusal::none) {
        return MovementBodyCheck{status, refusal, MovementCoverage::wholeMovement, source};
    };
    const auto duration = trajectory.duration();
    if (!source.identity || !source.revision || !boundary.source.identity
        || !boundary.source.revision || !boundary.center.finite() || !std::isfinite(boundary.radius)
        || boundary.radius < 0)
        return finish(MovementStatus::invalidSettings);
    if (source != boundary.source)
        return finish(MovementStatus::stale);
    if (!std::isfinite(duration) || duration < 0)
        return finish(MovementStatus::invalidInput);
    const auto radiusSquared =
        mul({boundary.radius, boundary.radius}, {boundary.radius, boundary.radius});
    if (!radiusSquared.valid())
        return finish(MovementStatus::numericRange);

    const auto sampleFailure = [&](double time) -> std::optional<MovementBodyCheck> {
        if (!context.work.consume(1))
            return finish(MovementStatus::workLimit);
        const auto sample = trajectory.sample(time);
        if (context.work.exhausted())
            return finish(MovementStatus::workLimit);
        if (sample.status != MovementStatus::ready)
            return finish(sample.status);
        const auto position = sample.sample.position;
        if (!position.finite())
            return finish(MovementStatus::invalidInput);
        if (boundary.radius == 0) {
            if (position != boundary.center)
                return finish(MovementStatus::refused, MovementRefusal::range);
        } else {
            const auto distance = squaredDistance(position, position, boundary.center);
            if (!distance.valid())
                return finish(MovementStatus::numericRange);
            if (distance.lo > radiusSquared.hi)
                return finish(MovementStatus::refused, MovementRefusal::range);
        }
        return {};
    };
    if (const auto failure = sampleFailure(0))
        return *failure;
    if (duration > 0) {
        if (const auto failure = sampleFailure(duration))
            return *failure;
    }

    struct Segment {
        double begin, end;
        std::size_t depth;
    };
    // Fixed 3D, one bound and at most one sample per visited segment.
    // With depth D, O(2^D) queries worst case and O(D) scratch for pending
    // right halves. The work grant may stop earlier. No allocation on the
    // first conclusive box. Trajectory callback costs are additional.
    std::pmr::vector<Segment> pending(&context.memory);
    Segment segment{0, duration, 0};
    for (;;) {
        if (!context.work.consume(1))
            return finish(MovementStatus::workLimit);
        const auto enclosure = trajectory.bounds(segment.begin, segment.end);
        if (context.work.exhausted())
            return finish(MovementStatus::workLimit);
        if (enclosure.status != MovementStatus::ready)
            return finish(enclosure.status);
        if (!enclosure.bounds)
            return finish(MovementStatus::invalidInput);
        const auto low = enclosure.bounds->minimum(), high = enclosure.bounds->maximum();
        const auto distance = squaredDistance(low, high, boundary.center);
        if (!distance.valid())
            return finish(MovementStatus::numericRange);
        const bool inside = boundary.radius == 0 ? low == boundary.center && high == boundary.center
                                                 : distance.hi <= radiusSquared.lo;
        if (inside) {
            if (pending.empty())
                return finish(MovementStatus::ready);
            segment = pending.back();
            pending.pop_back();
            continue;
        }
        const auto middle = std::midpoint(segment.begin, segment.end);
        if (middle == segment.begin || middle == segment.end)
            return finish(MovementStatus::unsupported, MovementRefusal::coverage);
        if (const auto failure = sampleFailure(middle))
            return *failure;
        if (segment.depth == boundary.maximumSubdivision)
            return finish(MovementStatus::unsupported, MovementRefusal::coverage);
        pending.push_back({middle, segment.end, segment.depth + 1});
        segment = {segment.begin, middle, segment.depth + 1};
    }
}
} // namespace rgn
