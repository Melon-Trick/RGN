#include <beyond_the_stars/motion/control/moving_deformation_candidates.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
namespace beyond_the_stars::moving_formation_detail::deformation_detail {
namespace {
float movementIncrement(const DeformationInput& in) {
    float step = in.work.settings.formation.spacing;
    for (const auto& agent : in.work.agents)
        step = std::max(step,
                        2 * agent.reservationRadius + in.work.settings.formation.clearanceMargin);
    return step;
}
std::size_t passLimit(const DeformationInput& in, float step) {
    if (in.from.size() > std::numeric_limits<std::size_t>::max() / 3)
        in.work.fail(PathStatus::budgetExceeded, Reason::interrupted);
    double bound = 3 * double(in.from.size());
    if (in.stationaryFrame)
        for (std::size_t i = 0; i < in.from.size(); ++i)
            for (std::size_t axis = 0; axis < 3; ++axis) {
                in.work.check();
                bound += std::ceil(std::abs(double(coordinate(in.to[i], axis))
                                            - double(coordinate(in.from[i], axis)))
                                   / double(step));
            }
    if (!std::isfinite(bound) || bound >= double(std::numeric_limits<std::size_t>::max()))
        in.work.fail(PathStatus::budgetExceeded, Reason::interrupted);
    const auto passes = static_cast<std::size_t>(bound);
    if (passes > in.work.settings.maximumChecks)
        in.work.fail(PathStatus::budgetExceeded, Reason::interrupted);
    return passes;
}
// One proposed member move is checked against both unchanged and already advanced members.
// A failed proposal leaves next unchanged; the final common certificate checks the whole batch.
bool advance(const DeformationInput& in,
             const OffsetTargets& current,
             OffsetTargets& next,
             std::size_t member,
             Vec3 target) {
    if (target == current[member])
        return false;
    for (std::size_t b = 0; b < current.size(); ++b)
        if (member != b && !pair(in, member, b, current[member], current[b], target, next[b]))
            return false;
    if (!permits(in, member, current[member], target))
        return false;
    next[member] = target;
    return true;
}
bool advanceMember(const DeformationInput& in,
                   const OffsetTargets& current,
                   OffsetTargets& next,
                   std::size_t member,
                   float step,
                   bool transverseFirst) {
    for (std::size_t ordinal = 0; ordinal < 3; ++ordinal) {
        const auto axis = transverseFirst && ordinal < 2 ? 1 - ordinal : ordinal;
        if (coordinate(current[member], axis) == coordinate(in.to[member], axis))
            continue;
        auto target = current[member];
        coordinate(target, axis, coordinate(in.to[member], axis));
        if (advance(in, current, next, member, target))
            return true;
        if (in.stationaryFrame) {
            const float delta = coordinate(in.to[member], axis) - coordinate(current[member], axis);
            coordinate(
                target, axis, coordinate(current[member], axis) + std::clamp(delta, -step, step));
            if (advance(in, current, next, member, target))
                return true;
        }
    }
    return false;
}
// Certified axis batches stay inside endpoint boxes, preserving member/slot identities.
// At most passLimit batches are proposed; pair/support probes consume the common Work quota.
DeformationSpan axisBatchesImpl(const DeformationInput& in, bool reverse, bool transverseFirst) {
    auto result = empty(in);
    result.knots.push_back(copy(in, in.from));
    auto current = copy(in, in.from);
    const float step = movementIncrement(in);
    if (!std::isfinite(step) || step <= 0)
        return empty(in);
    const auto passes = passLimit(in, step);
    for (std::size_t pass = 0; pass < passes; ++pass) {
        in.work.check();
        if (std::equal(current.begin(), current.end(), in.to.begin()))
            return result;
        auto next = copy(in, current);
        bool advanced = false;
        for (std::size_t order = 0; order < current.size(); ++order) {
            const auto member = reverse ? current.size() - 1 - order : order;
            if (advanceMember(in, current, next, member, step, transverseFirst))
                advanced = true;
        }
        if (!advanced)
            return empty(in);
        result.knots.push_back(copy(in, next));
        current = std::move(next);
    }
    return std::equal(current.begin(), current.end(), in.to.begin()) ? std::move(result)
                                                                     : empty(in);
}
} // namespace
DeformationSpan axisBatches(const DeformationInput& in) {
    return axisBatchesImpl(in, false, false);
}
DeformationSpan reverseAxisBatches(const DeformationInput& in) {
    return axisBatchesImpl(in, true, false);
}
DeformationSpan transverseBatches(const DeformationInput& in) {
    return axisBatchesImpl(in, false, true);
}
DeformationSpan reverseTransverseBatches(const DeformationInput& in) {
    return axisBatchesImpl(in, true, true);
}

} // namespace beyond_the_stars::moving_formation_detail::deformation_detail
