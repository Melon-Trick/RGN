#include <beyond_the_stars/motion/trajectory/smoothing_algorithms.h>

#include <cstddef>
namespace beyond_the_stars::trajectory_detail {
void gradientDescent(KnotStep& c) {
    const auto current = c.current;
    // Central finite differences of the shared geometric objective. Normalize
    // the descent direction, project onto the source envelope, then backtrack.
    // Neither differentiability nor feasibility of the proposal is assumed.
    const float h = c.settings.maximumKnotOffset / 128;
    Vec3 gradient{};
    for (const auto basis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}}) {
        const float plus = c.score(current + basis * h);
        const float minus = c.score(current - basis * h);
        gradient += basis * ((plus - minus) / (2 * h));
    }
    if (gradient.finite() && gradient.lengthSquared() > 0) {
        float rate = c.settings.maximumKnotOffset * .5F;
        const auto direction = -gradient.normalized(0);
        for (int search = 0; search < 8; ++search) {
            auto offset = current + direction * rate - c.anchor;
            if (offset.length() > c.settings.maximumKnotOffset)
                offset = offset.normalized(0) * c.settings.maximumKnotOffset;
            c.consider(c.anchor + offset);
            if (c.best != current)
                break;
            rate *= .5F;
        }
    }
}
} // namespace beyond_the_stars::trajectory_detail
