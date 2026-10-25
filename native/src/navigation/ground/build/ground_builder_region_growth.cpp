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
#include <cstddef>
#include <cstring>
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_assertions.h"
#include "ground_builder_regions_internal.h"

namespace
{
// Eight propagation steps bound watershed greediness independently of agent size. This keeps region
// topology deterministic across agent LODs; changing it requires the diagonal-corridor and tile-seam
// regression oracles to remain identical.
constexpr int watershedExpansionIterations = 8;

struct LevelStackEntry
{
	LevelStackEntry(int x_, int y_, int index_) : x(x_), y(y_), index(index_) {}
	int x;
	int y;
	int index;
};

bool floodRegion(int x, int y, int i,
						unsigned short level, unsigned short r,
						rgnGroundBuildCompactHeightfield& chf,
						unsigned short* srcReg, unsigned short* srcDist,
						rgnGroundBuildTempVector<LevelStackEntry>& stack)
{
	const int w = chf.width;

	const unsigned char area = chf.areas[i];

	// Flood fill mark region.
	stack.clear();
	stack.push_back(LevelStackEntry(x, y, i));
	srcReg[i] = r;
	srcDist[i] = 0;

	unsigned short lev = level >= 2 ? level-2 : 0;
	int count = 0;

	while (stack.size() > 0)
	{
		LevelStackEntry& back = stack.back();
		int cx = back.x;
		int cy = back.y;
		int ci = back.index;
		stack.pop_back();

		const rgnGroundBuildCompactSpan& cs = chf.spans[ci];

		// Check if any of the neighbours already have a valid region set.
		unsigned short ar = 0;
		for (int dir = 0; dir < 4; ++dir)
		{
			// 8 connected
			if (rgnGroundBuildGetCon(cs, dir) != RGN_GROUND_BUILD_NOT_CONNECTED)
			{
				const int ax = cx + rgnGroundBuildGetDirOffsetX(dir);
				const int ay = cy + rgnGroundBuildGetDirOffsetZ(dir);
				const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(cs, dir);
				if (chf.areas[ai] != area)
					continue;
				unsigned short nr = srcReg[ai];
				if (nr & RGN_GROUND_BUILD_BORDER_REG) // Do not take borders into account.
					continue;
				if (nr != 0 && nr != r)
				{
					ar = nr;
					break;
				}

				const rgnGroundBuildCompactSpan& as = chf.spans[ai];

				const int dir2 = (dir+1) & 0x3;
				if (rgnGroundBuildGetCon(as, dir2) != RGN_GROUND_BUILD_NOT_CONNECTED)
				{
					const int ax2 = ax + rgnGroundBuildGetDirOffsetX(dir2);
					const int ay2 = ay + rgnGroundBuildGetDirOffsetZ(dir2);
					const int ai2 = static_cast<int>(chf.cells[ax2+ay2*w].index) + rgnGroundBuildGetCon(as, dir2);
					if (chf.areas[ai2] != area)
						continue;
					unsigned short nr2 = srcReg[ai2];
					if (nr2 != 0 && nr2 != r)
					{
						ar = nr2;
						break;
					}
				}
			}
		}
		if (ar != 0)
		{
			srcReg[ci] = 0;
			continue;
		}

		count++;

		// Expand neighbours.
		for (int dir = 0; dir < 4; ++dir)
		{
			if (rgnGroundBuildGetCon(cs, dir) != RGN_GROUND_BUILD_NOT_CONNECTED)
			{
				const int ax = cx + rgnGroundBuildGetDirOffsetX(dir);
				const int ay = cy + rgnGroundBuildGetDirOffsetZ(dir);
				const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(cs, dir);
				if (chf.areas[ai] != area)
					continue;
				if (chf.dist[ai] >= lev && srcReg[ai] == 0)
				{
					srcReg[ai] = r;
					srcDist[ai] = 0;
					stack.push_back(LevelStackEntry(ax, ay, ai));
				}
			}
		}
	}

	return count > 0;
}

// Struct to keep track of entries in the region table that have been changed.
struct DirtyEntry
{
	DirtyEntry(int index_, unsigned short region_, unsigned short distance2_)
		: index(index_), region(region_), distance2(distance2_) {}
	int index;
	unsigned short region;
	unsigned short distance2;
};
void expandRegions(int maxIter, unsigned short level,
					      rgnGroundBuildCompactHeightfield& chf,
					      unsigned short* srcReg, unsigned short* srcDist,
					      rgnGroundBuildTempVector<LevelStackEntry>& stack,
					      bool fillStack)
{
	const int w = chf.width;
	const int h = chf.height;

	if (fillStack)
	{
		// Find cells revealed by the raised level.
		stack.clear();
		for (int y = 0; y < h; ++y)
		{
			for (int x = 0; x < w; ++x)
			{
				const rgnGroundBuildCompactCell& c = chf.cells[x+y*w];
				for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
				{
					if (chf.dist[i] >= level && srcReg[i] == 0 && chf.areas[i] != RGN_GROUND_BUILD_NULL_AREA)
					{
						stack.push_back(LevelStackEntry(x, y, i));
					}
				}
			}
		}
	}
	else // use cells in the input stack
	{
		// mark all cells which already have a region
		for (auto& entry : stack)
		{
			const int i = entry.index;
			if (srcReg[i] != 0)
				entry.index = -1;
		}
	}

	rgnGroundBuildTempVector<DirtyEntry> dirtyEntries;
	int iter = 0;
	while (stack.size() > 0)
	{
		int failed = 0;
		dirtyEntries.clear();

		for (auto& entry : stack)
		{
			const int x = entry.x;
			const int y = entry.y;
			const int i = entry.index;
			if (i < 0)
			{
				failed++;
				continue;
			}

			unsigned short r = srcReg[i];
			unsigned short d2 = 0xffff;
			const unsigned char area = chf.areas[i];
			const rgnGroundBuildCompactSpan& s = chf.spans[i];
			for (int dir = 0; dir < 4; ++dir)
			{
				if (rgnGroundBuildGetCon(s, dir) == RGN_GROUND_BUILD_NOT_CONNECTED) continue;
				const int ax = x + rgnGroundBuildGetDirOffsetX(dir);
				const int ay = y + rgnGroundBuildGetDirOffsetZ(dir);
				const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(s, dir);
				if (chf.areas[ai] != area) continue;
				if (srcReg[ai] > 0 && (srcReg[ai] & RGN_GROUND_BUILD_BORDER_REG) == 0)
				{
					if (static_cast<int>(srcDist[ai])+2 < static_cast<int>(d2))
					{
						r = srcReg[ai];
						d2 = srcDist[ai]+2;
					}
				}
			}
			if (r)
			{
				entry.index = -1; // mark as used
				dirtyEntries.push_back(DirtyEntry(i, r, d2));
			}
			else
			{
				failed++;
			}
		}

		// Copy entries that differ between src and dst to keep them in sync.
		for (const auto& entry : dirtyEntries) {
			const int idx = entry.index;
			srcReg[idx] = entry.region;
			srcDist[idx] = entry.distance2;
		}

		if (failed == stack.size())
			break;

		if (level > 0)
		{
			++iter;
			if (iter >= maxIter)
				break;
		}
	}
}



void sortCellsByLevel(unsigned short startLevel,
							  rgnGroundBuildCompactHeightfield& chf,
							  const unsigned short* srcReg,
							  unsigned int nbStacks, rgnGroundBuildTempVector<LevelStackEntry>* stacks,
							  unsigned short loglevelsPerStack) // the levels per stack (2 in our case) as a bit shift
{
	const int w = chf.width;
	const int h = chf.height;
	startLevel = startLevel >> loglevelsPerStack;

	for (unsigned int j=0; j<nbStacks; ++j)
		stacks[j].clear();

	// put all cells in the level range into the appropriate stacks
	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const rgnGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				if (chf.areas[i] == RGN_GROUND_BUILD_NULL_AREA || srcReg[i] != 0)
					continue;

				int level = chf.dist[i] >> loglevelsPerStack;
				int sId = startLevel - level;
				if (sId >= static_cast<int>(nbStacks))
					continue;
				if (sId < 0)
					sId = 0;

				stacks[sId].push_back(LevelStackEntry(x, y, i));
			}
		}
	}
}


void appendStacks(const rgnGroundBuildTempVector<LevelStackEntry>& srcStack,
						 rgnGroundBuildTempVector<LevelStackEntry>& dstStack,
						 const unsigned short* srcReg)
{
	for (const auto& entry : srcStack)
	{
		const int i = entry.index;
		if ((i < 0) || (srcReg[i] != 0))
			continue;
		dstStack.push_back(entry);
	}
}




}  // namespace

///
/// Non-null regions will consist of connected, non-overlapping walkable spans that form a single contour.
/// Contours will form simple polygons.
///
/// If multiple regions form an area that is smaller than @p minRegionArea, then all spans will be
/// re-assigned to the zero (null) region.
///
/// Watershed partitioning can result in smaller than necessary regions, especially in diagonal corridors.
/// @p mergeRegionArea helps reduce unnecessarily small regions.
///
/// See the #rgnGroundBuildConfig documentation for more information on the configuration parameters.
///
/// The region data will be available via the rgnGroundBuildCompactHeightfield::maxRegions
/// and rgnGroundBuildCompactSpan::reg fields.
///
/// @warning The distance field must be created using #rgnGroundBuildBuildDistanceField before attempting to build regions.
///
/// @see rgnGroundBuildCompactHeightfield, rgnGroundBuildCompactSpan, rgnGroundBuildBuildDistanceField, rgnGroundBuildBuildRegionsMonotone, rgnGroundBuildConfig
bool rgnGroundBuildBuildRegions(rgnGroundBuildContext* ctx, rgnGroundBuildCompactHeightfield& chf,
					const int borderSize, const std::int64_t minRegionArea, const std::int64_t mergeRegionArea)
try {
	rgnGroundBuildAssert(ctx);

	rgnGroundBuildScopedTimer timer(ctx, RGN_GROUND_BUILD_TIMER_BUILD_REGIONS);

	const int w = chf.width;
	const int h = chf.height;

	const auto spanCount = static_cast<std::size_t>(chf.spanCount);
	rgnGroundBuildScopedDelete<unsigned short> buf(static_cast<unsigned short*>(
	    rgnGroundBuildAlloc(sizeof(unsigned short) * spanCount * 2U, RGN_GROUND_BUILD_ALLOC_TEMP)));
    if (!buf)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildRegions: Out of memory 'tmp' (%d).", chf.spanCount*4);
		return false;
	}

	ctx->startTimer(RGN_GROUND_BUILD_TIMER_BUILD_REGIONS_WATERSHED);

	const int LOG_NB_STACKS = 3;
	const int NB_STACKS = 1 << LOG_NB_STACKS;
	rgnGroundBuildTempVector<LevelStackEntry> lvlStacks[NB_STACKS];
	for (auto& levelStack : lvlStacks)
		levelStack.reserve(256);

	rgnGroundBuildTempVector<LevelStackEntry> stack;
	stack.reserve(256);

	unsigned short* srcReg = buf;
	unsigned short* srcDist = buf+chf.spanCount;

	memset(srcReg, 0, sizeof(unsigned short) * spanCount);
	memset(srcDist, 0, sizeof(unsigned short) * spanCount);

	unsigned short regionId = 1;
	unsigned short level = (chf.maxDistance+1) & ~1;

	const int expandIters = watershedExpansionIterations;

	if (borderSize > 0)
	{
		// Make sure border will not overflow.
		const int bw = rgnGroundBuildMin(w, borderSize);
		const int bh = rgnGroundBuildMin(h, borderSize);

		// Paint regions
		rgnGroundBuildRegionsInternal::paintRectRegion(0, bw, 0, h, regionId|RGN_GROUND_BUILD_BORDER_REG, chf, srcReg); regionId++;
		rgnGroundBuildRegionsInternal::paintRectRegion(w-bw, w, 0, h, regionId|RGN_GROUND_BUILD_BORDER_REG, chf, srcReg); regionId++;
		rgnGroundBuildRegionsInternal::paintRectRegion(0, w, 0, bh, regionId|RGN_GROUND_BUILD_BORDER_REG, chf, srcReg); regionId++;
		rgnGroundBuildRegionsInternal::paintRectRegion(0, w, h-bh, h, regionId|RGN_GROUND_BUILD_BORDER_REG, chf, srcReg); regionId++;
	}

	chf.borderSize = borderSize;

	int sId = -1;
	while (level > 0)
	{
		level = level >= 2 ? level-2 : 0;
		sId = (sId+1) & (NB_STACKS-1);

//		ctx->startTimer(RGN_GROUND_BUILD_TIMER_DIVIDE_TO_LEVELS);

		if (sId == 0)
			sortCellsByLevel(level, chf, srcReg, NB_STACKS, lvlStacks, 1);
		else
			appendStacks(lvlStacks[sId-1], lvlStacks[sId], srcReg); // copy left overs from last level

//		ctx->stopTimer(RGN_GROUND_BUILD_TIMER_DIVIDE_TO_LEVELS);

		{
			rgnGroundBuildScopedTimer timerExpand(ctx, RGN_GROUND_BUILD_TIMER_BUILD_REGIONS_EXPAND);

			// Expand current regions until no empty connected cells found.
			expandRegions(expandIters, level, chf, srcReg, srcDist, lvlStacks[sId], false);
		}

		{
			rgnGroundBuildScopedTimer timerFloor(ctx, RGN_GROUND_BUILD_TIMER_BUILD_REGIONS_FLOOD);

			// Mark new regions with IDs.
			for (const auto& current : lvlStacks[sId])
			{
				const int x = current.x;
				const int y = current.y;
				const int i = current.index;
				if (i >= 0 && srcReg[i] == 0)
				{
					if (floodRegion(x, y, i, level, regionId, chf, srcReg, srcDist, stack))
					{
						// A failed flood consumes no ID. Certify only a formed private
                        // region; refusal returns before filtering/maxRegions/span writes.
                        if (!rgnGroundBuildRegionsInternal::isInteriorRegionId(regionId))
						{
							ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildRegions: Region ID overflow");
							return false;
						}

						regionId++;
					}
				}
			}
		}
	}

	// Expand current regions until no empty connected cells found.
	expandRegions(expandIters*8, 0, chf, srcReg, srcDist, stack, true);

	ctx->stopTimer(RGN_GROUND_BUILD_TIMER_BUILD_REGIONS_WATERSHED);

	{
		rgnGroundBuildScopedTimer timerFilter(ctx, RGN_GROUND_BUILD_TIMER_BUILD_REGIONS_FILTER);

		// Merge regions and filter out small regions.
		rgnGroundBuildTempVector<int> overlaps;
		chf.maxRegions = regionId;
		if (!rgnGroundBuildRegionsInternal::mergeAndFilterRegions(
		        ctx, minRegionArea, mergeRegionArea, chf.maxRegions, chf, srcReg, overlaps))
			return false;

		// If overlapping regions were found during merging, split those regions.
		if (overlaps.size() > 0)
		{
			ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildRegions: %lld overlapping regions.", static_cast<long long>(overlaps.size()));
		}
	}

	// Write the result out.
	for (int i = 0; i < chf.spanCount; ++i)
		chf.spans[i].reg = srcReg[i];

	return true;
} catch (const rgnGroundBuildStorageFailure&) {
    // RAII releases candidate scratch; the owning provider keeps published state.
    return false;
}
