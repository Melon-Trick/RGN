#include <rgn/motion/control/formation/moving/deformation_candidates.h>
#include <rgn/motion/control/formation/moving/deformation.h>

#include <array>
#include <span>
namespace rgn::moving_formation_detail::deformation_detail {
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

} // namespace rgn::moving_formation_detail::deformation_detail
