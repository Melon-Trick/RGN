#include <beyond_the_stars/motion/control/formation_motion_validation.h>
#include <beyond_the_stars/motion/control/formation_separation_workspace.h>
#include <beyond_the_stars/motion/control/moving_deformation_candidates.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <span>
namespace beyond_the_stars::moving_formation_detail::deformation_detail {
OffsetTargets copy(const DeformationInput& in, std::span<const Vec3> source) {
    auto result = in.work.storage<Vec3>();
    result.assign(source.begin(), source.end());
    return result;
}
DeformationSpan empty(const DeformationInput& in) {
    return DeformationSpan{in.work.storage<OffsetTargets>()};
}
bool pair(
    const DeformationInput& in, std::size_t a, std::size_t b, Vec3 pa, Vec3 pb, Vec3 qa, Vec3 qb) {
    in.work.check();
    return separated(pa + in.offset[a],
                     pb + in.offset[b],
                     qa + in.offset[a],
                     qb + in.offset[b],
                     in.work.agents[a].reservationRadius,
                     in.work.agents[b].reservationRadius);
}
bool permits(const DeformationInput& in, std::size_t member, Vec3 from, Vec3 to) {
    return !in.stationaryFrame
           || in.work.permits(member,
                              in.stationaryFrame->transformPoint(from),
                              in.stationaryFrame->transformPoint(to));
}
bool supportedEndpoints(const DeformationInput& in) {
    for (std::size_t member = 0; member < in.from.size(); ++member)
        if (!permits(in, member, in.from[member], in.from[member])
            || !permits(in, member, in.to[member], in.to[member]))
            return false;
    return true;
}
Certificate certify(const DeformationInput& in, const DeformationSpan& span) {
    if (span.knots.size() < 2)
        return Certificate::separation;
    for (const auto& knot : span.knots) {
        if (knot.size() != in.from.size())
            in.work.fail(PathStatus::invalidRequest, Reason::invalidInput);
        for (const auto point : knot) {
            in.work.check();
            if (!point.finite())
                return Certificate::separation;
        }
    }
    if (!std::equal(span.knots.front().begin(), span.knots.front().end(), in.from.begin())
        || !std::equal(span.knots.back().begin(), span.knots.back().end(), in.to.begin()))
        in.work.fail(PathStatus::invalidRequest, Reason::invalidInput);
    auto scratch = in.work.storage<FormationSweepBounds>();
    for (std::size_t k = 1; k < span.knots.size(); ++k)
        if (separationConflict(in.work, {span.knots[k - 1], span.knots[k], in.offset}, scratch))
            return Certificate::separation;
    for (std::size_t k = 1; k < span.knots.size(); ++k)
        for (std::size_t member = 0; member < in.from.size(); ++member)
            if (!permits(in, member, span.knots[k - 1][member], span.knots[k][member]))
                return Certificate::terrain;
    return Certificate::accepted;
}

} // namespace beyond_the_stars::moving_formation_detail::deformation_detail
