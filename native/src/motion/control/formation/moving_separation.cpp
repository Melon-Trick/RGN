#include <beyond_the_stars/motion/control/formation_motion_validation.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>

#include "beyond_the_stars/motion/control/formation_separation_workspace.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars::moving_formation_detail {
namespace {
FormationSweepBounds bounds(Work& work, std::size_t member, Vec3 from, Vec3 to) {
    work.check();
    const auto& agent = work.agents[member];
    from = from + agent.reservationOffset;
    to = to + agent.reservationOffset;
    if (!from.finite() || !to.finite()) {
        work.result.failedAgent = agent.id;
        work.fail(PathStatus::noPath, Reason::separation);
    }
    const std::array a{double(from.x), double(from.y), double(from.z)},
        b{double(to.x), double(to.y), double(to.z)};
    FormationSweepBounds result;
    result.member = member;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        // Outward slack also covers the float arithmetic of the shared narrow phase.
        // Touching bounds remain candidates; this filter never certifies an overlap.
        const double scale =
            std::max({1., std::abs(a[axis]), std::abs(b[axis]), double(agent.reservationRadius)});
        const double extent = double(agent.reservationRadius)
                              + 32 * double(std::numeric_limits<float>::epsilon()) * scale;
        result.low[axis] = std::min(a[axis], b[axis]) - extent;
        result.high[axis] = std::max(a[axis], b[axis]) + extent;
    }
    return result;
}
bool overlaps(const FormationSweepBounds& a, const FormationSweepBounds& b) {
    for (std::size_t axis = 0; axis < 3; ++axis)
        if (a.high[axis] < b.low[axis] || b.high[axis] < a.low[axis])
            return false;
    return true;
}
void certifyPair(Work& work,
                 std::span<const Vec3> from,
                 std::span<const Vec3> to,
                 std::size_t a,
                 std::size_t b) {
    work.check();
    if (!separated(from[a] + work.agents[a].reservationOffset,
                   from[b] + work.agents[b].reservationOffset,
                   to[a] + work.agents[a].reservationOffset,
                   to[b] + work.agents[b].reservationOffset,
                   work.agents[a].reservationRadius,
                   work.agents[b].reservationRadius)) {
        work.result.failedAgent = work.agents[a].id;
        work.fail(PathStatus::noPath, Reason::separation);
    }
}
} // namespace
void Work::certifySeparation(std::span<const Vec3> from, std::span<const Vec3> to) {
    if (from.size() != agents.size() || to.size() != agents.size())
        fail(PathStatus::invalidRequest, Reason::invalidInput);
    // A short scalar loop costs less than constructing and sorting bounds for small groups.
    if (agents.size() <= 8) {
        for (std::size_t a = 0; a < agents.size(); ++a)
            for (std::size_t b = a + 1; b < agents.size(); ++b)
                certifyPair(*this, from, to, a, b);
        return;
    }
    separationBounds.resize(agents.size());
    std::array<double, 3> low{}, high{};
    for (std::size_t member = 0; member < agents.size(); ++member) {
        auto& box = separationBounds[member];
        box = bounds(*this, member, from[member], to[member]);
        for (std::size_t axis = 0; axis < 3; ++axis) {
            low[axis] = member ? std::min(low[axis], box.low[axis]) : box.low[axis];
            high[axis] = member ? std::max(high[axis], box.high[axis]) : box.high[axis];
        }
    }
    std::size_t axis{};
    for (std::size_t other = 1; other < 3; ++other)
        if (high[other] - low[other] > high[axis] - low[axis])
            axis = other;
    std::sort(separationBounds.begin(), separationBounds.end(), [&](const auto& a, const auto& b) {
        check();
        return a.low[axis] == b.low[axis] ? a.member < b.member : a.low[axis] < b.low[axis];
    });
    for (std::size_t a = 0; a < separationBounds.size(); ++a)
        for (std::size_t b = a + 1; b < separationBounds.size(); ++b) {
            check();
            const auto& first = separationBounds[a];
            const auto& second = separationBounds[b];
            if (second.low[axis] > first.high[axis])
                break;
            if (overlaps(first, second))
                certifyPair(*this, from, to, first.member, second.member);
        }
}
} // namespace beyond_the_stars::moving_formation_detail
