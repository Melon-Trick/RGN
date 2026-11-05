// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/trajectory_clearance.h"
#include "../detail/velocity_projection.h"
#include <algorithm>
#include <numeric>
#include <vector>

namespace rgn::avoidance_detail {
namespace {
using interval_detail::Interval;
using interval_detail::add;
using interval_detail::down;
using interval_detail::mul;

struct TimeSlab {
    double begin, end;
    unsigned depth;
};

double lowerGap(double point, double low, double high) {
    if (point < low)
        return std::max(0., down(low - point));
    if (point > high)
        return std::max(0., down(point - high));
    return 0;
}

Interval distanceSquared(const Aabb& bounds, Vec3 center) {
    const auto low = bounds.minimum(), high = bounds.maximum();
    const Vec3 gap{lowerGap(center.x, low.x, high.x),
                   lowerGap(center.y, low.y, high.y),
                   lowerGap(center.z, low.z, high.z)};
    return dotBounds(gap, gap);
}
} // namespace

MovementStatus verifySweptClearance(MovementTrajectory& path,
                                    const Aabb& root,
                                    std::span<const SweptPeer> peers,
                                    double peerSpeed,
                                    unsigned maximumSubdivision,
                                    WorkContext& context) {
    if (peers.empty())
        return MovementStatus::ready;
    TimeSlab slab{0, path.duration(), 0};
    auto bounds = root;
    std::pmr::vector<TimeSlab> pending(&context.memory);
    // B visited time slabs and K local peers: O(B*K) interval tests and at
    // most B-1 additional model-bound calls. DFS keeps one pending right slab
    // per active level, O(depth) scratch, no recursive stack or retained state.
    // Model-bound cost and caller's peer/index storage are separate.
    while (true) {
        if (!context.work.consume(1))
            return MovementStatus::workLimit;
        const auto travel = mul({peerSpeed, peerSpeed}, {slab.end, slab.end});
        bool separated = true;
        for (const auto& peer : peers) {
            if (!context.work.consume(1))
                return MovementStatus::workLimit;
            const auto radius = add({peer.minimumDistance, peer.minimumDistance}, travel);
            const auto required = mul(radius, radius);
            const auto distance = distanceSquared(bounds, peer.center);
            if (!required.valid() || !distance.valid())
                return MovementStatus::numericRange;
            if (distance.lo <= required.hi) {
                separated = false;
                break;
            }
        }
        if (separated) {
            if (pending.empty())
                return MovementStatus::ready;
            slab = pending.back();
            pending.pop_back();
        } else {
            const auto middle = std::midpoint(slab.begin, slab.end);
            if (slab.depth == maximumSubdivision || middle <= slab.begin || middle >= slab.end)
                return MovementStatus::unsupported;
            pending.push_back({middle, slab.end, slab.depth + 1});
            slab = {slab.begin, middle, slab.depth + 1};
        }
        const auto next = path.bounds(slab.begin, slab.end);
        if (next.status != MovementStatus::ready)
            return next.status;
        if (!next.bounds)
            return MovementStatus::invalidInput;
        bounds = *next.bounds;
    }
}
} // namespace rgn::avoidance_detail
