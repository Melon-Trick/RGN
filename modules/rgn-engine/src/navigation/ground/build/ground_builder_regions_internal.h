//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty.  In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
//
#pragma once
#include <cstdint>

#include "ground_builder.h"
#include "ground_builder_allocation.h"

namespace rgnGroundBuildRegionsInternal
{

// Zero is unassigned; the high bit belongs exclusively to painted border regions.
// Certify a newly formed interior identity before filtering or publishing spans.
// No user quota is introduced. O(1) time and auxiliary/retained memory, without
// allocation, callback, mutation or lifetime transfer. Producers keep their
// existing cursor and consume it only when a private region is actually formed.
[[nodiscard]] constexpr bool isInteriorRegionId(std::uint16_t id) noexcept {
    return id != 0 && id < RGN_GROUND_BUILD_BORDER_REG;
}

template <class Region>
void addUniqueFloorRegion(Region& reg, int n) {
	for (const int floor : reg.floors)
		if (floor == n)
			return;
	reg.floors.push_back(n);
}

template <class Regions>
void remapRegions(Regions& regions, int nreg, unsigned short& maxRegionId,
                  const rgnGroundBuildCompactHeightfield& chf, unsigned short* srcReg) {
	for (int i = 0; i < nreg; ++i)
	{
		regions[i].remap = false;
		if (regions[i].id == 0) continue;				// Skip nil regions.
		if (regions[i].id & RGN_GROUND_BUILD_BORDER_REG) continue;    // Skip external regions.
		regions[i].remap = true;
	}

	unsigned short regIdGen = 0;
	for (int i = 0; i < nreg; ++i)
	{
		if (!regions[i].remap)
			continue;
		unsigned short oldId = regions[i].id;
		unsigned short newId = ++regIdGen;
		for (int j = i; j < nreg; ++j)
		{
			if (regions[j].id == oldId)
			{
				regions[j].id = newId;
				regions[j].remap = false;
			}
		}
	}
	maxRegionId = regIdGen;

	// Remap regions.
	for (int i = 0; i < chf.spanCount; ++i)
	{
		if ((srcReg[i] & RGN_GROUND_BUILD_BORDER_REG) == 0)
			srcReg[i] = regions[srcReg[i]].id;
	}
}

// Paint the half-open rectangle in an already bounded compact field; null-area spans stay null.
// Shared by watershed and both sweep policies, with border corners overwritten in caller order.
void paintRectRegion(int minx, int maxx, int miny, int maxy, unsigned short regId,
                     rgnGroundBuildCompactHeightfield& chf, unsigned short* srcReg);

bool mergeAndFilterRegions(rgnGroundBuildContext* ctx,
                           std::int64_t minRegionArea,
                           std::int64_t mergeRegionSize,
                           unsigned short& maxRegionId,
                           rgnGroundBuildCompactHeightfield& chf,
                           unsigned short* srcReg,
                           rgnGroundBuildTempVector<int>& overlaps);

bool mergeAndFilterLayerRegions(rgnGroundBuildContext* ctx,
                                std::int64_t minRegionArea,
                                unsigned short& maxRegionId,
                                rgnGroundBuildCompactHeightfield& chf,
                                unsigned short* srcReg);

}  // namespace rgnGroundBuildRegionsInternal
