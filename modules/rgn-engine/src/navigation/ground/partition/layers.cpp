#include <rgn/navigation/ground/partition/strategy.h>

#include <ground_builder.h>
namespace rgn::ground::build_detail {
bool layers(const RegionPartitionInput& input) {
    return rgnGroundBuildBuildLayerRegions(
        &input.context, input.field, partitionBorderCells, input.minimumRegionArea);
}
} // namespace rgn::ground::build_detail
