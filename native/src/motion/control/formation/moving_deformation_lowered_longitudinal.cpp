#include <beyond_the_stars/motion/control/moving_deformation_candidates.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
namespace beyond_the_stars::moving_formation_detail::deformation_detail {
DeformationSpan loweredLongitudinal(const DeformationInput& input) {
    return layered(input, longitudinalFirst, -1);
}
} // namespace beyond_the_stars::moving_formation_detail::deformation_detail
