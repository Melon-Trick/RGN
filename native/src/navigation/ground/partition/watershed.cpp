#include <rgn/navigation/ground/partition/strategy.h>

#include <ground_builder.h>
namespace rgn::ground::build_detail {
bool watershed(const RegionPartitionInput& input) {
    return rgnGroundBuildBuildDistanceField(&input.context, input.field)
           && rgnGroundBuildBuildRegions(&input.context,
                                         input.field,
                                         partitionBorderCells,
                                         input.minimumRegionArea,
                                         input.mergedRegionArea);
}
} // namespace rgn::ground::build_detail
