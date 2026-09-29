#include <beyond_the_stars/motion/control/formation_motion_validation.h>
#include <beyond_the_stars/motion/control/moving_deformation_candidates.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h> // IWYU pragma: keep (Work member access)

#include <algorithm>
#include <cstddef>
#include <limits>
#include <utility>
namespace beyond_the_stars::moving_formation_detail::deformation_detail {
DeformationSpan compactLongitudinalLanes(const DeformationInput& in) {
    auto result = empty(in);
    auto lanes = in.work.storage<float>(in.from.size());
    double center{};
    float radius{};
    for (std::size_t i = 0; i < lanes.size(); ++i) {
        center += double(in.from[i].x) + double(in.to[i].x);
        radius = std::max(radius, in.work.agents[i].reservationRadius);
    }
    const float spacing = std::max(in.work.settings.formation.spacing,
                                   2 * radius + in.work.settings.formation.clearanceMargin);
    for (std::size_t a = lanes.size(); a-- > 0;)
        for (std::size_t b = a + 1; b < lanes.size(); ++b) {
            in.work.check();
            Vec3 pa = in.from[a] + in.offset[a], pb = in.from[b] + in.offset[b],
                 qa = in.to[a] + in.offset[a], qb = in.to[b] + in.offset[b];
            pa.x = pb.x = qa.x = qb.x = 0;
            if (!separated(pa,
                           pb,
                           qa,
                           qb,
                           in.work.agents[a].reservationRadius,
                           in.work.agents[b].reservationRadius))
                lanes[a] = std::max(lanes[a], lanes[b] + spacing);
        }
    const auto bounds = std::minmax_element(lanes.begin(), lanes.end());
    const float shift = static_cast<float>(center / (2 * double(lanes.size())))
                        - .5F * (*bounds.first + *bounds.second);
    auto first = copy(in, in.from), second = copy(in, in.to);
    for (std::size_t i = 0; i < lanes.size(); ++i)
        first[i].x = second[i].x = lanes[i] + shift;
    result.knots.push_back(copy(in, in.from));
    result.knots.push_back(std::move(first));
    result.knots.push_back(std::move(second));
    result.knots.push_back(copy(in, in.to));
    return result;
}
namespace {
DeformationSpan alignedLanes(const DeformationInput& in, bool forward) {
    auto result = compactLongitudinalLanes(in);
    float low = std::numeric_limits<float>::max(), high = -low, targetLow = low, targetHigh = high;
    for (std::size_t i = 0; i < in.from.size(); ++i) {
        in.work.check();
        low = std::min(low, result.knots[1][i].x);
        high = std::max(high, result.knots[1][i].x);
        targetLow = std::min({targetLow, in.from[i].x, in.to[i].x});
        targetHigh = std::max({targetHigh, in.from[i].x, in.to[i].x});
    }
    const float shift = forward ? targetLow - low : targetHigh - high;
    for (std::size_t k = 1; k + 1 < result.knots.size(); ++k)
        for (auto& point : result.knots[k])
            point.x += shift;
    return result;
}
} // namespace
DeformationSpan forwardLanes(const DeformationInput& in) {
    return alignedLanes(in, true);
}
DeformationSpan backwardLanes(const DeformationInput& in) {
    return alignedLanes(in, false);
}

} // namespace beyond_the_stars::moving_formation_detail::deformation_detail
