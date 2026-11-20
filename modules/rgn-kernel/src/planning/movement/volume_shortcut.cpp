// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/volume_shortcut.h"
#include "../volume_status.h"
#include <rgn/support/interval_arithmetic.h>
#include <cfenv>

namespace rgn::movement_detail {
namespace {
using namespace interval_detail;

Interval fraction(double coordinate, double from, Interval positiveDelta) {
    const auto delta = add({coordinate, coordinate}, {-from, -from});
    if (!delta.valid())
        return invalid();
    return {down(delta.lo / (delta.lo < 0 ? positiveDelta.lo : positiveDelta.hi)),
            up(delta.hi / (delta.hi < 0 ? positiveDelta.hi : positiveDelta.lo))};
}

bool overlapsSegment(const Aabb& box, Vec3 from, Vec3 target) {
    const auto lo = box.minimum(), hi = box.maximum();
    const std::array start{from.x, from.y, from.z}, end{target.x, target.y, target.z};
    const std::array lower{lo.x, lo.y, lo.z}, upper{hi.x, hi.y, hi.z};
    Interval range{0, 1};
    for (std::size_t axis = 0; axis < start.size(); ++axis) {
        const auto a = start[axis], b = end[axis];
        if (a == b) {
            if (a < lower[axis] || a > upper[axis])
                return false;
            continue;
        }
        const auto positive =
            add({std::max(a, b), std::max(a, b)}, {-std::min(a, b), -std::min(a, b)});
        if (!positive.valid() || positive.lo <= 0)
            continue; // The axis cannot prove separation at this precision.
        const bool reverse = a > b;
        const auto first =
            reverse ? fraction(-upper[axis], -a, positive) : fraction(lower[axis], a, positive);
        const auto last =
            reverse ? fraction(-lower[axis], -a, positive) : fraction(upper[axis], a, positive);
        if (!first.valid() || !last.valid())
            continue;
        range = {std::max(range.lo, first.lo), std::min(range.hi, last.hi)};
        if (range.lo > range.hi)
            return false;
    }
    return true;
}
}

VolumeVisibility volumeVisibility(
    const Volume& volume, Vec3 from, Vec3 target, std::size_t scratchBytes, WorkContext& context) {
    using Status = SearchSourceStatus;
    if (std::fegetround() != FE_TONEAREST)
        return {Status::unsupported, false};
    const auto enclosing = Aabb::fromCorners(
        {std::min(from.x, target.x), std::min(from.y, target.y), std::min(from.z, target.z)},
        {std::max(from.x, target.x), std::max(from.y, target.y), std::max(from.z, target.z)});
    if (!enclosing)
        return {Status::numericRange, false};
    struct Covered final : VolumeCellSink {
        Vec3 from, target;
        bool blocked{};
        Covered(Vec3 from, Vec3 target) : from(from), target(target) {}
        bool offer(const VolumeCell& cell) override {
            blocked = blocked
                      || (cell.region != VolumeRegion::free
                          && overlapsSegment(cell.bounds, from, target));
            return !blocked;
        }
    } covered{from, target};
    // N visited cells, O(N) geometry work and O(1) callback storage. The
    // volume owns bounded traversal scratch. Closed slabs and outward
    // rounding allow conservative refusals near boundaries. This chord
    // filter never authorizes the body or the model's actual trajectory.
    const auto visited = volume.visit(*enclosing, covered, scratchBytes, context);
    if (visited.status == VolumeStatus::stopped && covered.blocked)
        return {Status::ready, false};
    return {planning_detail::volumeSourceStatus(visited.status),
            visited.status == VolumeStatus::ready && !covered.blocked};
}
}
