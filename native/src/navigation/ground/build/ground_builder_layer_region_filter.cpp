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
#include <cstdint>
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_regions_internal.h"

namespace
{

struct rgnGroundBuildRegion
{
	explicit rgnGroundBuildRegion(unsigned short i) : id(i) {}

	int spanCount{};					// Number of spans belonging to this region
	unsigned short id;				// ID of the region
	unsigned char areaType{};		// Are type.
	bool remap{};
	bool visited{};
	bool overlap{};
	bool connectsToBorder{};
	unsigned short ymin{0xffff};
	unsigned short ymax{};
	rgnGroundBuildTempVector<int> connections;
	rgnGroundBuildTempVector<int> floors;
};


void addUniqueConnection(rgnGroundBuildRegion& reg, int n)
{
	for (const int connection : reg.connections)
		if (connection == n)
			return;
	reg.connections.push_back(n);
}



}  // namespace

bool rgnGroundBuildRegionsInternal::mergeAndFilterLayerRegions(
    rgnGroundBuildContext* ctx, std::int64_t minRegionArea, unsigned short& maxRegionId,
    rgnGroundBuildCompactHeightfield& chf, unsigned short* srcReg)
{
	const int w = chf.width;
	const int h = chf.height;

	const int nreg = maxRegionId+1;
	rgnGroundBuildTempVector<rgnGroundBuildRegion> regions;

	// Construct regions
	if (!regions.reserve(nreg)) {
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "mergeAndFilterLayerRegions: Out of memory 'regions' (%d).", nreg);
		return false;
	}
	for (int i = 0; i < nreg; ++i)
		regions.push_back(rgnGroundBuildRegion(static_cast<unsigned short>(i)));

	// Find region neighbours and overlapping regions.
	rgnGroundBuildTempVector<int> lregs(32);
	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const rgnGroundBuildCompactCell& c = chf.cells[x+y*w];

			lregs.clear();

			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const rgnGroundBuildCompactSpan& s = chf.spans[i];
				const unsigned char area = chf.areas[i];
				const unsigned short ri = srcReg[i];
				if (ri == 0 || ri >= nreg) continue;
				rgnGroundBuildRegion& reg = regions[ri];

				reg.spanCount++;
				reg.areaType = area;

				reg.ymin = rgnGroundBuildMin(reg.ymin, s.y);
				reg.ymax = rgnGroundBuildMax(reg.ymax, s.y);

				// Collect all region layers.
				lregs.push_back(ri);

				// Update neighbours
				for (int dir = 0; dir < 4; ++dir)
				{
					if (rgnGroundBuildGetCon(s, dir) != RGN_GROUND_BUILD_NOT_CONNECTED)
					{
						const int ax = x + rgnGroundBuildGetDirOffsetX(dir);
						const int ay = y + rgnGroundBuildGetDirOffsetZ(dir);
						const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(s, dir);
						const unsigned short rai = srcReg[ai];
						if (rai > 0 && rai < nreg && rai != ri)
							addUniqueConnection(reg, rai);
						if (rai & RGN_GROUND_BUILD_BORDER_REG)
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
						rgnGroundBuildRegion& ri = regions[lregs[i]];
						rgnGroundBuildRegion& rj = regions[lregs[j]];
						rgnGroundBuildRegionsInternal::addUniqueFloorRegion(ri, lregs[j]);
						rgnGroundBuildRegionsInternal::addUniqueFloorRegion(rj, lregs[i]);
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
	rgnGroundBuildTempVector<int> stack(32);
	for (int i = 1; i < nreg; ++i)
	{
		rgnGroundBuildRegion& root = regions[i];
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
			rgnGroundBuildRegion& reg = regions[stack[0]];
			for (int j = 0; j < stack.size()-1; ++j)
				stack[j] = stack[j+1];
			stack.resize(stack.size()-1);

            const int ncons = static_cast<int>(reg.connections.size());
            for (int j = 0; j < ncons; ++j)
			{
				const int nei = reg.connections[j];
				rgnGroundBuildRegion& regn = regions[nei];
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
					rgnGroundBuildRegionsInternal::addUniqueFloorRegion(root, floor);
				root.ymin = rgnGroundBuildMin(root.ymin, regn.ymin);
				root.ymax = rgnGroundBuildMax(root.ymax, regn.ymax);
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
	remapRegions(regions, nreg, maxRegionId, chf, srcReg);

	return true;
}
