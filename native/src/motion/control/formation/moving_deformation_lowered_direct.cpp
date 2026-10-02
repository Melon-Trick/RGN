#include <rgn/motion/control/moving_deformation_candidates.h>
#include <rgn/motion/control/moving_formation_deformation.h>
namespace rgn::moving_formation_detail::deformation_detail {
DeformationSpan loweredDirect(const DeformationInput& input) {
    return layered(input, direct, -1);
}
} // namespace rgn::moving_formation_detail::deformation_detail
