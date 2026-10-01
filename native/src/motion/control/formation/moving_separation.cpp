#include <beyond_the_stars/motion/control/formation_motion_validation.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>

#include "beyond_the_stars/motion/control/formation_separation_workspace.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars::moving_formation_detail {
namespace {
Vec3 offset(const Work& work, const FormationSweepInput& input, std::size_t member) {
    return input.offsets.empty() ? work.agents[member].reservationOffset : input.offsets[member];
}
std::optional<FormationSweepBounds>
bounds(Work& work, const FormationSweepInput& input, std::size_t member) {
    work.check();
    const auto& agent = work.agents[member];
    const auto from = input.from[member] + offset(work, input, member);
    const auto to = input.to[member] + offset(work, input, member);
    if (!from.finite() || !to.finite())
        return std::nullopt;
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
bool separatedPair(Work& work, const FormationSweepInput& input, std::size_t a, std::size_t b) {
    work.check();
    return separated(input.from[a] + offset(work, input, a),
                     input.from[b] + offset(work, input, b),
                     input.to[a] + offset(work, input, a),
                     input.to[b] + offset(work, input, b),
                     work.agents[a].reservationRadius,
                     work.agents[b].reservationRadius);
}
} // namespace
std::optional<std::size_t>
separationConflict(Work& work,
                   const FormationSweepInput& input,
                   SharedBudgetVector<FormationSweepBounds>& separationBounds) {
    const auto agents = work.agents;
    if (input.from.size() != agents.size() || input.to.size() != agents.size()
        || (!input.offsets.empty() && input.offsets.size() != agents.size()))
        work.fail(PathStatus::invalidRequest, Reason::invalidInput);
    // A short scalar loop costs less than constructing and sorting bounds for small groups.
    if (agents.size() <= 8) {
        for (std::size_t a = 0; a < agents.size(); ++a)
            for (std::size_t b = a + 1; b < agents.size(); ++b)
                if (!separatedPair(work, input, a, b))
                    return a;
        return std::nullopt;
    }
    if (separationBounds.size() != agents.size()) {
        separationBounds.resize(agents.size());
        for (std::size_t member = 0; member < agents.size(); ++member)
            separationBounds[member].member = member;
    }
    std::array<double, 3> low{}, high{};
    for (std::size_t index = 0; index < agents.size(); ++index) {
        auto& box = separationBounds[index];
        const auto member = box.member;
        const auto generated = bounds(work, input, member);
        if (!generated)
            return member;
        box = *generated;
        for (std::size_t axis = 0; axis < 3; ++axis) {
            low[axis] = index ? std::min(low[axis], box.low[axis]) : box.low[axis];
            high[axis] = index ? std::max(high[axis], box.high[axis]) : box.high[axis];
        }
    }
    std::size_t axis{};
    for (std::size_t other = 1; other < 3; ++other)
        if (high[other] - low[other] > high[axis] - low[axis])
            axis = other;
    const auto ordered = [&](const auto& a, const auto& b) {
        work.check();
        return a.low[axis] == b.low[axis] ? a.member < b.member : a.low[axis] < b.low[axis];
    };
    // Keep the previous permutation, but regenerate every bound. Adjacent time steps
    // usually keep their spatial order; changing axis or crossing members falls back
    // to the same sort. Both paths remain interruptible through the common quota.
    if (!std::is_sorted(separationBounds.begin(), separationBounds.end(), ordered)) {
        try {
            std::sort(separationBounds.begin(), separationBounds.end(), ordered);
        } catch (...) {
            // An interrupted sort need not preserve a usable index permutation.
            separationBounds.clear();
            throw;
        }
    }
    for (std::size_t a = 0; a < separationBounds.size(); ++a)
        for (std::size_t b = a + 1; b < separationBounds.size(); ++b) {
            work.check();
            const auto& first = separationBounds[a];
            const auto& second = separationBounds[b];
            if (second.low[axis] > first.high[axis])
                break;
            if (overlaps(first, second) && !separatedPair(work, input, first.member, second.member))
                return first.member;
        }
    return std::nullopt;
}
void Work::certifySeparation(std::span<const Vec3> from, std::span<const Vec3> to) {
    if (const auto conflict = separationConflict(*this, {from, to, {}}, separationBounds)) {
        result.failedAgent = agents[*conflict].id;
        fail(PathStatus::noPath, Reason::separation);
    }
}
} // namespace beyond_the_stars::moving_formation_detail
