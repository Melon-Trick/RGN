#pragma once

#include "ground_builder.h"

namespace btsGroundBuildRegionsInternal
{

bool mergeAndFilterRegions(btsGroundBuildContext* ctx,
                           int minRegionArea,
                           int mergeRegionSize,
                           unsigned short& maxRegionId,
                           btsGroundBuildCompactHeightfield& chf,
                           unsigned short* srcReg,
                           btsGroundBuildTempVector<int>& overlaps);

bool mergeAndFilterLayerRegions(btsGroundBuildContext* ctx,
                                int minRegionArea,
                                unsigned short& maxRegionId,
                                btsGroundBuildCompactHeightfield& chf,
                                unsigned short* srcReg);

}  // namespace btsGroundBuildRegionsInternal
