
#include <beyond_the_stars/motion/avoidance/avoidance_motion_algorithm.h>
#include <beyond_the_stars/motion/avoidance/reciprocal/physical_modes.h>
#include <beyond_the_stars/navigation/foundation/static_algorithm_table.h>

#include <array>
#include <utility>

namespace beyond_the_stars::avoidance_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable modes{
    std::array{std::pair{AvoidanceMotionAlgorithm::orca, ReciprocalStrategy{&orcaMotionPlane, &orcaIntentCorrection}},
               std::pair{AvoidanceMotionAlgorithm::reciprocalBraking, ReciprocalStrategy{&reciprocalBrakingPlane, nullptr}}}};
}
const ReciprocalStrategy* motionStrategy(AvoidanceMotionAlgorithm selected) noexcept {
    return modes.find(selected);
}
ReciprocalPlaneFunction motionPlaneFunction(AvoidanceMotionAlgorithm selected) noexcept {
    const auto* found = motionStrategy(selected);
    return found ? found->plane : nullptr;
}
} // namespace beyond_the_stars::avoidance_detail
