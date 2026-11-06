// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/trajectory_clearance.h"
#include "../detail/velocity_projection.h"
#include <rgn/motion/avoidance.h>
#include <rgn/movement/engagement.h>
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

double lowerGap(double low, double high, double otherLow, double otherHigh) {
    if (otherHigh < low)
        return std::max(0., down(low - otherHigh));
    if (otherLow > high)
        return std::max(0., down(otherLow - high));
    return 0;
}

Interval distanceSquared(const Aabb& bounds, Vec3 otherLow, Vec3 otherHigh) {
    const auto low = bounds.minimum(), high = bounds.maximum();
    const Vec3 gap{lowerGap(low.x, high.x, otherLow.x, otherHigh.x),
                   lowerGap(low.y, high.y, otherLow.y, otherHigh.y),
                   lowerGap(low.z, high.z, otherLow.z, otherHigh.z)};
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
    // B visited time slabs, K peers and A branches across those peers:
    // O(B*(K+A)) interval tests and at
    // most B-1 additional model-bound calls. DFS keeps one pending right slab
    // per active level, O(depth) scratch, no recursive stack or retained state.
    // Each eligible branch is checked separately to preserve the space between
    // trajectories. Sorted windows allow stopping at the first future switch.
    // Callback costs are separate.
    while (true) {
        if (!context.work.consume(1))
            return MovementStatus::workLimit;
        const auto travel = mul({peerSpeed, peerSpeed}, {slab.end, slab.end});
        bool separated = true;
        for (const auto& peer : peers) {
            if (!context.work.consume(1))
                return MovementStatus::workLimit;
            const Interval base{peer.minimumDistance, peer.minimumDistance};
            auto radius = add(base, travel);
            auto low = peer.center, high = peer.center;
            if (peer.engagement || peer.trajectory) {
                const auto occupied = peer.engagement
                                          ? peer.engagement->bounds(slab.begin, slab.end, context)
                                          : peer.trajectory->bounds(slab.begin, slab.end);
                if (occupied.status != MovementStatus::ready)
                    return occupied.status;
                if (!occupied.bounds)
                    return MovementStatus::invalidInput;
                low = occupied.bounds->minimum();
                high = occupied.bounds->maximum();
                radius = base;
            }
            const auto required = mul(radius, radius);
            const auto distance = distanceSquared(bounds, low, high);
            if (!required.valid() || !distance.valid())
                return MovementStatus::numericRange;
            if (distance.lo <= required.hi) {
                separated = false;
                break;
            }
            const auto branchCount = peer.window ? peer.window->size() : peer.contingency ? 1u : 0u;
            const auto windowRevision = peer.window ? peer.window->revision() : SourceRevision{};
            for (std::size_t i = 0; i < branchCount; ++i) {
                if (!context.work.consume(1))
                    return MovementStatus::workLimit;
                const auto& branch = peer.window ? peer.window->branch(i) : *peer.contingency;
                const auto revision = branch.description().revision;
                const auto switchOffset = branch.description().switchOffset;
                if (slab.end < switchOffset)
                    break;
                const auto alternate =
                    branch.bounds(std::max(slab.begin, switchOffset), slab.end, context);
                if (branch.description().revision != revision
                    || (peer.window
                        && (peer.window->revision() != windowRevision
                            || peer.window->size() != branchCount)))
                    return MovementStatus::stale;
                if (alternate.status != MovementStatus::ready)
                    return alternate.status;
                if (!alternate.bounds)
                    return MovementStatus::invalidInput;
                const auto gap = distanceSquared(
                    bounds, alternate.bounds->minimum(), alternate.bounds->maximum());
                if (!gap.valid())
                    return MovementStatus::numericRange;
                if (gap.lo <= required.hi) {
                    separated = false;
                    break;
                }
            }
            if (!separated)
                break;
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
