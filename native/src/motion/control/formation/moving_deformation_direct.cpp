#include <beyond_the_stars/motion/control/moving_deformation_candidates.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>

#include <cstddef>
#include <utility>
namespace beyond_the_stars::moving_formation_detail::deformation_detail {
DeformationSpan direct(const DeformationInput& in) {
    auto result = empty(in);
    result.knots.push_back(copy(in, in.from));
    result.knots.push_back(copy(in, in.to));
    return result;
}
DeformationSpan longitudinalFirst(const DeformationInput& in) {
    auto result = empty(in);
    auto knot = copy(in, in.from);
    for (std::size_t i = 0; i < knot.size(); ++i)
        knot[i].x = in.to[i].x;
    result.knots.push_back(copy(in, in.from));
    result.knots.push_back(std::move(knot));
    result.knots.push_back(copy(in, in.to));
    return result;
}
DeformationSpan transverseFirst(const DeformationInput& in) {
    auto result = empty(in);
    auto knot = copy(in, in.to);
    for (std::size_t i = 0; i < knot.size(); ++i)
        knot[i].x = in.from[i].x;
    result.knots.push_back(copy(in, in.from));
    result.knots.push_back(std::move(knot));
    result.knots.push_back(copy(in, in.to));
    return result;
}

} // namespace beyond_the_stars::moving_formation_detail::deformation_detail
