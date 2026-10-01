#include <beyond_the_stars/motion/control/moving_deformation_candidates.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>

#include <array>
#include <span>
namespace beyond_the_stars::moving_formation_detail::deformation_detail {
namespace {
constexpr std::array<DeformationBuilder, 10> localBuilders{direct,
                                                           longitudinalFirst,
                                                           transverseFirst,
                                                           axisBatches,
                                                           reverseAxisBatches,
                                                           transverseBatches,
                                                           reverseTransverseBatches,
                                                           compactLongitudinalLanes,
                                                           forwardLanes,
                                                           backwardLanes};
constexpr std::array<DeformationBuilder, 20> builders{direct,
                                                      longitudinalFirst,
                                                      transverseFirst,
                                                      axisBatches,
                                                      reverseAxisBatches,
                                                      transverseBatches,
                                                      reverseTransverseBatches,
                                                      compactLongitudinalLanes,
                                                      forwardLanes,
                                                      backwardLanes,
                                                      forwardAssembly,
                                                      backwardAssembly,
                                                      rightAssembly,
                                                      leftAssembly,
                                                      liftedTransverse,
                                                      liftedLongitudinal,
                                                      liftedDirect,
                                                      loweredTransverse,
                                                      loweredLongitudinal,
                                                      loweredDirect};
} // namespace
std::span<const DeformationBuilder> localCandidates() noexcept {
    return localBuilders;
}
std::span<const DeformationBuilder> candidates() noexcept {
    return builders;
}

} // namespace beyond_the_stars::moving_formation_detail::deformation_detail
