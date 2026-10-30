#include <rgn/navigation/ground/partition/strategy.h>

#include <ground_builder.h>
namespace rgn::ground::build_detail {
bool monotone(const RegionPartitionInput& input) {
    return rgnGroundBuildBuildRegionsMonotone(&input.context,
                                              input.field,
                                              partitionBorderCells,
                                              input.minimumRegionArea,
                                              input.mergedRegionArea);
}
} // namespace rgn::ground::build_detail
