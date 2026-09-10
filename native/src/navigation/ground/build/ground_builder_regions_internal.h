#pragma once

#include "ground_builder.h"

namespace btsGroundBuildRegionsInternal
{

// Paint the half-open rectangle in an already bounded compact field; null-area spans stay null.
// Shared by watershed and both sweep policies, with border corners overwritten in caller order.
void paintRectRegion(int minx, int maxx, int miny, int maxy, unsigned short regId,
                     btsGroundBuildCompactHeightfield& chf, unsigned short* srcReg);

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
