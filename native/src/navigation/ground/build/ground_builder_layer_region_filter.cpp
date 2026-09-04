//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by BeyondTheStars contributors in 2026.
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
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_regions_internal.h"

namespace
{

struct btsGroundBuildRegion
{
	explicit btsGroundBuildRegion(unsigned short i) : id(i) {}

	int spanCount{};					// Number of spans belonging to this region
	unsigned short id;				// ID of the region
	unsigned char areaType{};		// Are type.
	bool remap{};
	bool visited{};
	bool overlap{};
	bool connectsToBorder{};
	unsigned short ymin{0xffff};
	unsigned short ymax{};
	btsGroundBuildTempVector<int> connections;
	btsGroundBuildTempVector<int> floors;
};


void addUniqueConnection(btsGroundBuildRegion& reg, int n)
{
	for (const int connection : reg.connections)
		if (connection == n)
			return;
	reg.connections.push_back(n);
}

void addUniqueFloorRegion(btsGroundBuildRegion& reg, int n)
{
	for (const int floor : reg.floors)
		if (floor == n)
			return;
	reg.floors.push_back(n);
}

}  // namespace

bool btsGroundBuildRegionsInternal::mergeAndFilterLayerRegions(
    btsGroundBuildContext* ctx, int minRegionArea, unsigned short& maxRegionId,
    btsGroundBuildCompactHeightfield& chf, unsigned short* srcReg)
{
	const int w = chf.width;
	const int h = chf.height;

	const int nreg = maxRegionId+1;
	btsGroundBuildTempVector<btsGroundBuildRegion> regions;

	// Construct regions
	if (!regions.reserve(nreg)) {
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "mergeAndFilterLayerRegions: Out of memory 'regions' (%d).", nreg);
		return false;
	}
	for (int i = 0; i < nreg; ++i)
		regions.push_back(btsGroundBuildRegion(static_cast<unsigned short>(i)));

	// Find region neighbours and overlapping regions.
	btsGroundBuildTempVector<int> lregs(32);
	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];

			lregs.clear();

			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const btsGroundBuildCompactSpan& s = chf.spans[i];
				const unsigned char area = chf.areas[i];
				const unsigned short ri = srcReg[i];
				if (ri == 0 || ri >= nreg) continue;
				btsGroundBuildRegion& reg = regions[ri];

				reg.spanCount++;
				reg.areaType = area;

				reg.ymin = btsGroundBuildMin(reg.ymin, s.y);
				reg.ymax = btsGroundBuildMax(reg.ymax, s.y);

				// Collect all region layers.
				lregs.push_back(ri);

				// Update neighbours
				for (int dir = 0; dir < 4; ++dir)
				{
					if (btsGroundBuildGetCon(s, dir) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int ax = x + btsGroundBuildGetDirOffsetX(dir);
						const int ay = y + btsGroundBuildGetDirOffsetZ(dir);
						const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, dir);
						const unsigned short rai = srcReg[ai];
						if (rai > 0 && rai < nreg && rai != ri)
							addUniqueConnection(reg, rai);
						if (rai & BTS_GROUND_BUILD_BORDER_REG)
							reg.connectsToBorder = true;
					}
				}

			}

			// Update overlapping regions.
			for (int i = 0; i < lregs.size()-1; ++i)
			{
				for (int j = i+1; j < lregs.size(); ++j)
				{
					if (lregs[i] != lregs[j])
					{
						btsGroundBuildRegion& ri = regions[lregs[i]];
						btsGroundBuildRegion& rj = regions[lregs[j]];
						addUniqueFloorRegion(ri, lregs[j]);
						addUniqueFloorRegion(rj, lregs[i]);
					}
				}
			}

		}
	}

	// Create 2D layers from regions.
	unsigned short layerId = 1;

	for (int i = 0; i < nreg; ++i)
		regions[i].id = 0;

	// Merge montone regions to create non-overlapping areas.
	btsGroundBuildTempVector<int> stack(32);
	for (int i = 1; i < nreg; ++i)
	{
		btsGroundBuildRegion& root = regions[i];
		// Skip already visited.
		if (root.id != 0)
			continue;

		// Start search.
		root.id = layerId;

		stack.clear();
		stack.push_back(i);

		while (stack.size() > 0)
		{
			// Pop front
			btsGroundBuildRegion& reg = regions[stack[0]];
			for (int j = 0; j < stack.size()-1; ++j)
				stack[j] = stack[j+1];
			stack.resize(stack.size()-1);

            const int ncons = static_cast<int>(reg.connections.size());
            for (int j = 0; j < ncons; ++j)
			{
				const int nei = reg.connections[j];
				btsGroundBuildRegion& regn = regions[nei];
				// Skip already visited.
				if (regn.id != 0)
					continue;
				// Skip if different area type, do not connect regions with different area type.
				if (reg.areaType != regn.areaType)
					continue;
				// Skip if the neighbour is overlapping root region.
				bool overlap = false;
				for (const int floor : root.floors)
				{
					if (floor == nei)
					{
						overlap = true;
						break;
					}
				}
				if (overlap)
					continue;

				// Deepen
				stack.push_back(nei);

				// Mark layer id
				regn.id = layerId;
				// Merge current layers to root.
				for (const int floor : regn.floors)
					addUniqueFloorRegion(root, floor);
				root.ymin = btsGroundBuildMin(root.ymin, regn.ymin);
				root.ymax = btsGroundBuildMax(root.ymax, regn.ymax);
				root.spanCount += regn.spanCount;
				regn.spanCount = 0;
				root.connectsToBorder = root.connectsToBorder || regn.connectsToBorder;
			}
		}

		layerId++;
	}

	// Remove small regions
	for (int i = 0; i < nreg; ++i)
	{
		if (regions[i].spanCount > 0 && regions[i].spanCount < minRegionArea && !regions[i].connectsToBorder)
		{
			unsigned short reg = regions[i].id;
			for (int j = 0; j < nreg; ++j)
				if (regions[j].id == reg)
					regions[j].id = 0;
		}
	}

	// Compress region Ids.
	for (int i = 0; i < nreg; ++i)
	{
		regions[i].remap = false;
		if (regions[i].id == 0) continue;				// Skip nil regions.
		if (regions[i].id & BTS_GROUND_BUILD_BORDER_REG) continue;    // Skip external regions.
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
		if ((srcReg[i] & BTS_GROUND_BUILD_BORDER_REG) == 0)
			srcReg[i] = regions[srcReg[i]].id;
	}

	return true;
}
