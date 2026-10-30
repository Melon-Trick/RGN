#include <rgn/motion/control/formation/moving/deformation_candidates.h>
#include <rgn/motion/control/formation/moving/deformation.h>
namespace rgn::moving_formation_detail::deformation_detail {
DeformationSpan loweredLongitudinal(const DeformationInput& input) {
    return layered(input, longitudinalFirst, -1);
}
} // namespace rgn::moving_formation_detail::deformation_detail
