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

void removeAdjacentNeighbours(btsGroundBuildRegion& reg)
{
	// Remove adjacent duplicates.
	for (int i = 0; i < reg.connections.size() && reg.connections.size() > 1; )
	{
		const int ni = (i + 1) % static_cast<int>(reg.connections.size());
		if (reg.connections[i] == reg.connections[ni])
		{
			// Remove duplicate
			for (int j = i; j < reg.connections.size()-1; ++j)
				reg.connections[j] = reg.connections[j+1];
			reg.connections.pop_back();
		}
		else
			++i;
	}
}

void replaceNeighbour(btsGroundBuildRegion& reg, unsigned short oldId, unsigned short newId)
{
	bool neiChanged = false;
	for (int& connection : reg.connections)
	{
		if (connection == oldId)
		{
			connection = newId;
			neiChanged = true;
		}
	}
	for (int& floor : reg.floors)
	{
		if (floor == oldId)
			floor = newId;
	}
	if (neiChanged)
		removeAdjacentNeighbours(reg);
}

bool canMergeWithRegion(const btsGroundBuildRegion& rega, const btsGroundBuildRegion& regb)
{
	if (rega.areaType != regb.areaType)
		return false;
	int n = 0;
	for (const int connection : rega.connections)
	{
		if (connection == regb.id)
			n++;
	}
	if (n > 1)
		return false;
	for (const int floor : rega.floors)
	{
		if (floor == regb.id)
			return false;
	}
	return true;
}
void addUniqueFloorRegion(btsGroundBuildRegion& reg, int n)
{
	for (const int floor : reg.floors)
		if (floor == n)
			return;
	reg.floors.push_back(n);
}

bool mergeRegions(btsGroundBuildRegion& rega, btsGroundBuildRegion& regb)
{
	unsigned short aid = rega.id;
	unsigned short bid = regb.id;

	// Duplicate current neighbourhood.
	btsGroundBuildTempVector<int> acon;
	acon.resize(rega.connections.size());
	for (int i = 0; i < rega.connections.size(); ++i)
		acon[i] = rega.connections[i];
	btsGroundBuildTempVector<int>& bcon = regb.connections;

	// Find insertion point on A.
	int insa = -1;
	for (int i = 0; i < acon.size(); ++i)
	{
		if (acon[i] == bid)
		{
			insa = i;
			break;
		}
	}
	if (insa == -1)
		return false;

	// Find insertion point on B.
	int insb = -1;
	for (int i = 0; i < bcon.size(); ++i)
	{
		if (bcon[i] == aid)
		{
			insb = i;
			break;
		}
	}
	if (insb == -1)
		return false;

	// Merge neighbours.
	rega.connections.clear();
	for (int i = 0, ni = static_cast<int>(acon.size()); i < ni-1; ++i)
	{
		rega.connections.push_back(acon[(insa+1+i) % ni]);
	}

	for (int i = 0, ni = static_cast<int>(bcon.size()); i < ni-1; ++i)
	{
		rega.connections.push_back(bcon[(insb+1+i) % ni]);
	}

	removeAdjacentNeighbours(rega);

	for (const int floor : regb.floors)
		addUniqueFloorRegion(rega, floor);
	rega.spanCount += regb.spanCount;
	regb.spanCount = 0;
	regb.connections.resize(0);

	return true;
}

bool isRegionConnectedToBorder(const btsGroundBuildRegion& reg)
{
	// Region is connected to border if
	// one of the neighbours is null id.
	for (const int connection : reg.connections)
	{
		if (connection == 0)
			return true;
	}
	return false;
}

bool isSolidEdge(btsGroundBuildCompactHeightfield& chf, const unsigned short* srcReg,
						int x, int y, int i, int dir)
{
	const btsGroundBuildCompactSpan& s = chf.spans[i];
	unsigned short r = 0;
	if (btsGroundBuildGetCon(s, dir) != BTS_GROUND_BUILD_NOT_CONNECTED)
	{
		const int ax = x + btsGroundBuildGetDirOffsetX(dir);
		const int ay = y + btsGroundBuildGetDirOffsetY(dir);
		const int ai = static_cast<int>(chf.cells[ax+ay*chf.width].index) + btsGroundBuildGetCon(s, dir);
		r = srcReg[ai];
	}
	if (r == srcReg[i])
		return false;
	return true;
}

void walkContour(int x, int y, int i, int dir,
						btsGroundBuildCompactHeightfield& chf,
						const unsigned short* srcReg,
						btsGroundBuildTempVector<int>& cont)
{
	int startDir = dir;
	int starti = i;

	const btsGroundBuildCompactSpan& ss = chf.spans[i];
	unsigned short curReg = 0;
	if (btsGroundBuildGetCon(ss, dir) != BTS_GROUND_BUILD_NOT_CONNECTED)
	{
		const int ax = x + btsGroundBuildGetDirOffsetX(dir);
		const int ay = y + btsGroundBuildGetDirOffsetY(dir);
		const int ai = static_cast<int>(chf.cells[ax+ay*chf.width].index) + btsGroundBuildGetCon(ss, dir);
		curReg = srcReg[ai];
	}
	cont.push_back(curReg);

	int iter = 0;
	while (++iter < 40000)
	{
		const btsGroundBuildCompactSpan& s = chf.spans[i];

		if (isSolidEdge(chf, srcReg, x, y, i, dir))
		{
			// Choose the edge corner
			unsigned short r = 0;
			if (btsGroundBuildGetCon(s, dir) != BTS_GROUND_BUILD_NOT_CONNECTED)
			{
				const int ax = x + btsGroundBuildGetDirOffsetX(dir);
				const int ay = y + btsGroundBuildGetDirOffsetY(dir);
				const int ai = static_cast<int>(chf.cells[ax+ay*chf.width].index) + btsGroundBuildGetCon(s, dir);
				r = srcReg[ai];
			}
			if (r != curReg)
			{
				curReg = r;
				cont.push_back(curReg);
			}

			dir = (dir+1) & 0x3;  // Rotate CW
		}
		else
		{
			int ni = -1;
			const int nx = x + btsGroundBuildGetDirOffsetX(dir);
			const int ny = y + btsGroundBuildGetDirOffsetY(dir);
			if (btsGroundBuildGetCon(s, dir) != BTS_GROUND_BUILD_NOT_CONNECTED)
			{
				const btsGroundBuildCompactCell& nc = chf.cells[nx+ny*chf.width];
				ni = static_cast<int>(nc.index) + btsGroundBuildGetCon(s, dir);
			}
			if (ni == -1)
			{
				// Should not happen.
				return;
			}
			x = nx;
			y = ny;
			i = ni;
			dir = (dir+3) & 0x3;	// Rotate CCW
		}

		if (starti == i && startDir == dir)
		{
			break;
		}
	}

	// Remove adjacent duplicates.
	if (cont.size() > 1)
	{
		for (int j = 0; j < cont.size(); )
		{
			const int nj = (j + 1) % static_cast<int>(cont.size());
			if (cont[j] == cont[nj])
			{
				for (int k = j; k < cont.size()-1; ++k)
					cont[k] = cont[k+1];
				cont.pop_back();
			}
			else
				++j;
		}
	}
}

}  // namespace


bool btsGroundBuildRegionsInternal::mergeAndFilterRegions(
    btsGroundBuildContext* ctx, int minRegionArea, int mergeRegionSize,
    unsigned short& maxRegionId, btsGroundBuildCompactHeightfield& chf,
    unsigned short* srcReg, btsGroundBuildTempVector<int>& overlaps)
{
	const int w = chf.width;
	const int h = chf.height;

	const int nreg = maxRegionId+1;
	btsGroundBuildTempVector<btsGroundBuildRegion> regions;
	if (!regions.reserve(nreg)) {
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "mergeAndFilterRegions: Out of memory 'regions' (%d).", nreg);
		return false;
	}

	// Construct regions
	for (int i = 0; i < nreg; ++i)
		regions.push_back(btsGroundBuildRegion(static_cast<unsigned short>(i)));

	// Find edge of a region and find connections around the contour.
	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				unsigned short r = srcReg[i];
				if (r == 0 || r >= nreg)
					continue;

				btsGroundBuildRegion& reg = regions[r];
				reg.spanCount++;

				// Update floors.
				for (int j = static_cast<int>(c.index); j < ni; ++j)
				{
					if (i == j) continue;
					unsigned short floorId = srcReg[j];
					if (floorId == 0 || floorId >= nreg)
						continue;
					if (floorId == r)
						reg.overlap = true;
					addUniqueFloorRegion(reg, floorId);
				}

				// Have found contour
				if (reg.connections.size() > 0)
					continue;

				reg.areaType = chf.areas[i];

				// Check if this cell is next to a border.
				int ndir = -1;
				for (int dir = 0; dir < 4; ++dir)
				{
					if (isSolidEdge(chf, srcReg, x, y, i, dir))
					{
						ndir = dir;
						break;
					}
				}

				if (ndir != -1)
				{
					// The cell is at border.
					// Walk around the contour to find all the neighbours.
					walkContour(x, y, i, ndir, chf, srcReg, reg.connections);
				}
			}
		}
	}

	// Remove too small regions.
	btsGroundBuildTempVector<int> stack(32);
	btsGroundBuildTempVector<int> trace(32);
	for (int i = 0; i < nreg; ++i)
	{
		btsGroundBuildRegion& reg = regions[i];
		if (reg.id == 0 || (reg.id & BTS_GROUND_BUILD_BORDER_REG))
			continue;
		if (reg.spanCount == 0)
			continue;
		if (reg.visited)
			continue;

		// Count the total size of all the connected regions.
		// Also keep track of the regions connects to a tile border.
		bool connectsToBorder = false;
		int spanCount = 0;
		stack.clear();
		trace.clear();

		reg.visited = true;
		stack.push_back(i);

		while (stack.size())
		{
			// Pop
			int ri = stack.back(); stack.pop_back();

			btsGroundBuildRegion& creg = regions[ri];

			spanCount += creg.spanCount;
			trace.push_back(ri);

			for (const int connection : creg.connections)
			{
				if (connection & BTS_GROUND_BUILD_BORDER_REG)
				{
					connectsToBorder = true;
					continue;
				}
				btsGroundBuildRegion& neireg = regions[connection];
				if (neireg.visited)
					continue;
				if (neireg.id == 0 || (neireg.id & BTS_GROUND_BUILD_BORDER_REG))
					continue;
				// Visit
				stack.push_back(neireg.id);
				neireg.visited = true;
			}
		}

		// If the accumulated regions size is too small, remove it.
		// Do not remove areas which connect to tile borders
		// as their size cannot be estimated correctly and removing them
		// can potentially remove necessary areas.
		if (spanCount < minRegionArea && !connectsToBorder)
		{
			// Kill all visited regions.
			for (const int regionIndex : trace)
			{
				regions[regionIndex].spanCount = 0;
				regions[regionIndex].id = 0;
			}
		}
	}

	// Merge too small regions to neighbour regions.
	int mergeCount = 0 ;
	do
	{
		mergeCount = 0;
		for (int i = 0; i < nreg; ++i)
		{
			btsGroundBuildRegion& reg = regions[i];
			if (reg.id == 0 || (reg.id & BTS_GROUND_BUILD_BORDER_REG))
				continue;
			if (reg.overlap)
				continue;
			if (reg.spanCount == 0)
				continue;

			// Check to see if the region should be merged.
			if (reg.spanCount > mergeRegionSize && isRegionConnectedToBorder(reg))
				continue;

			// Small region with more than 1 connection.
			// Or region which is not connected to a border at all.
			// Find smallest neighbour region that connects to this one.
			int smallest = 0xfffffff;
			unsigned short mergeId = reg.id;
			for (int j = 0; j < reg.connections.size(); ++j)
			{
				if (reg.connections[j] & BTS_GROUND_BUILD_BORDER_REG) continue;
				btsGroundBuildRegion& mreg = regions[reg.connections[j]];
				if (mreg.id == 0 || (mreg.id & BTS_GROUND_BUILD_BORDER_REG) || mreg.overlap) continue;
				if (mreg.spanCount < smallest &&
					canMergeWithRegion(reg, mreg) &&
					canMergeWithRegion(mreg, reg))
				{
					smallest = mreg.spanCount;
					mergeId = mreg.id;
				}
			}
			// Found new id.
			if (mergeId != reg.id)
			{
				unsigned short oldId = reg.id;
				btsGroundBuildRegion& target = regions[mergeId];

				// Merge neighbours.
				if (mergeRegions(target, reg))
				{
					// Fixup regions pointing to current region.
					for (int j = 0; j < nreg; ++j)
					{
						if (regions[j].id == 0 || (regions[j].id & BTS_GROUND_BUILD_BORDER_REG)) continue;
						// If another region was already merged into current region
						// change the nid of the previous region too.
						if (regions[j].id == oldId)
							regions[j].id = mergeId;
						// Replace the current region with the new one if the
						// current regions is neighbour.
						replaceNeighbour(regions[j], oldId, mergeId);
					}
					mergeCount++;
				}
			}
		}
	}
	while (mergeCount > 0);

	// Compress region Ids.
	for (int i = 0; i < nreg; ++i)
	{
		regions[i].remap = false;
		if (regions[i].id == 0) continue;       // Skip nil regions.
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

	// Return regions that we found to be overlapping.
	for (int i = 0; i < nreg; ++i)
		if (regions[i].overlap)
			overlaps.push_back(regions[i].id);

	return true;
}
