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
#include <cstddef>
#include <cstring>
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_assertions.h"
#include "ground_builder_regions_internal.h"

namespace
{

void paintRectRegion(int minx, int maxx, int miny, int maxy, unsigned short regId,
							btsGroundBuildCompactHeightfield& chf, unsigned short* srcReg)
{
	const int w = chf.width;
	for (int y = miny; y < maxy; ++y)
	{
		for (int x = minx; x < maxx; ++x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				if (chf.areas[i] != BTS_GROUND_BUILD_NULL_AREA)
					srcReg[i] = regId;
			}
		}
	}
}


constexpr unsigned short BTS_GROUND_BUILD_NULL_NEI = 0xffff;

struct btsGroundBuildSweepSpan
{
	unsigned short rid;	// row id
	unsigned short id;	// region id
	unsigned short ns;	// number samples
	unsigned short nei;	// neighbour id
};

}  // namespace

/// @par
///
/// Non-null regions will consist of connected, non-overlapping walkable spans that form a single contour.
/// Contours will form simple polygons.
///
/// If multiple regions form an area that is smaller than @p minRegionArea, then all spans will be
/// re-assigned to the zero (null) region.
///
/// Partitioning can result in smaller than necessary regions. @p mergeRegionArea helps
/// reduce unnecessarily small regions.
///
/// See the #btsGroundBuildConfig documentation for more information on the configuration parameters.
///
/// The region data will be available via the btsGroundBuildCompactHeightfield::maxRegions
/// and btsGroundBuildCompactSpan::reg fields.
///
/// @warning The distance field must be created using #btsGroundBuildBuildDistanceField before attempting to build regions.
///
/// @see btsGroundBuildCompactHeightfield, btsGroundBuildCompactSpan, btsGroundBuildBuildDistanceField, btsGroundBuildBuildRegionsMonotone, btsGroundBuildConfig
bool btsGroundBuildBuildRegionsMonotone(btsGroundBuildContext* ctx, btsGroundBuildCompactHeightfield& chf,
							const int borderSize, const int minRegionArea, const int mergeRegionArea)
{
	btsGroundBuildAssert(ctx);

	btsGroundBuildScopedTimer timer(ctx, BTS_GROUND_BUILD_TIMER_BUILD_REGIONS);

	const int w = chf.width;
	const int h = chf.height;
	unsigned short id = 1;
	const auto spanCount = static_cast<std::size_t>(chf.spanCount);

    btsGroundBuildScopedDelete<unsigned short> srcReg(static_cast<unsigned short*>(
        btsGroundBuildAlloc(sizeof(unsigned short) * spanCount, BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!srcReg)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildRegionsMonotone: Out of memory 'src' (%d).", chf.spanCount);
		return false;
	}
	memset(srcReg, 0, sizeof(unsigned short) * spanCount);

	const int nsweeps = btsGroundBuildMax(chf.width,chf.height);
	const auto sweepCount = static_cast<std::size_t>(nsweeps);
    btsGroundBuildScopedDelete<btsGroundBuildSweepSpan> sweeps(
        static_cast<btsGroundBuildSweepSpan*>(btsGroundBuildAlloc(
            sizeof(btsGroundBuildSweepSpan) * sweepCount, BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!sweeps)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildRegionsMonotone: Out of memory 'sweeps' (%d).", nsweeps);
		return false;
	}


	// Mark border regions.
	if (borderSize > 0)
	{
		// Make sure border will not overflow.
		const int bw = btsGroundBuildMin(w, borderSize);
		const int bh = btsGroundBuildMin(h, borderSize);
		// Paint regions
		paintRectRegion(0, bw, 0, h, id|BTS_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
		paintRectRegion(w-bw, w, 0, h, id|BTS_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
		paintRectRegion(0, w, 0, bh, id|BTS_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
		paintRectRegion(0, w, h-bh, h, id|BTS_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
	}

	chf.borderSize = borderSize;

	btsGroundBuildTempVector<int> prev(256);

	// Sweep one line at a time.
	for (int y = borderSize; y < h-borderSize; ++y)
	{
		// Collect spans from this row.
		prev.resize(id+1);
		memset(&prev[0],0,sizeof(int)*id);
		unsigned short rid = 1;

		for (int x = borderSize; x < w-borderSize; ++x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];

			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const btsGroundBuildCompactSpan& s = chf.spans[i];
				if (chf.areas[i] == BTS_GROUND_BUILD_NULL_AREA) continue;

				// -x
				unsigned short previd = 0;
				if (btsGroundBuildGetCon(s, 0) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					const int ax = x + btsGroundBuildGetDirOffsetX(0);
					const int ay = y + btsGroundBuildGetDirOffsetY(0);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, 0);
					if ((srcReg[ai] & BTS_GROUND_BUILD_BORDER_REG) == 0 && chf.areas[i] == chf.areas[ai])
						previd = srcReg[ai];
				}

				if (!previd)
				{
					previd = rid++;
					sweeps[previd].rid = previd;
					sweeps[previd].ns = 0;
					sweeps[previd].nei = 0;
				}

				// -y
				if (btsGroundBuildGetCon(s,3) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					const int ax = x + btsGroundBuildGetDirOffsetX(3);
					const int ay = y + btsGroundBuildGetDirOffsetY(3);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, 3);
					if (srcReg[ai] && (srcReg[ai] & BTS_GROUND_BUILD_BORDER_REG) == 0 && chf.areas[i] == chf.areas[ai])
					{
						unsigned short nr = srcReg[ai];
						if (!sweeps[previd].nei || sweeps[previd].nei == nr)
						{
							sweeps[previd].nei = nr;
							sweeps[previd].ns++;
							prev[nr]++;
						}
						else
						{
							sweeps[previd].nei = BTS_GROUND_BUILD_NULL_NEI;
						}
					}
				}

				srcReg[i] = previd;
			}
		}

		// Create unique ID.
		for (int i = 1; i < rid; ++i)
		{
            if (sweeps[i].nei != BTS_GROUND_BUILD_NULL_NEI && sweeps[i].nei != 0
                && prev[sweeps[i].nei] == static_cast<int>(sweeps[i].ns)) {
                sweeps[i].id = sweeps[i].nei;
            } else {
                sweeps[i].id = id++;
            }
        }

		// Remap IDs
		for (int x = borderSize; x < w-borderSize; ++x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];

			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				if (srcReg[i] > 0 && srcReg[i] < rid)
					srcReg[i] = sweeps[srcReg[i]].id;
			}
		}
	}


	{
		btsGroundBuildScopedTimer timerFilter(ctx, BTS_GROUND_BUILD_TIMER_BUILD_REGIONS_FILTER);

		// Merge regions and filter out small regions.
		btsGroundBuildTempVector<int> overlaps;
		chf.maxRegions = id;
		if (!btsGroundBuildRegionsInternal::mergeAndFilterRegions(
		        ctx, minRegionArea, mergeRegionArea, chf.maxRegions, chf, srcReg, overlaps))
			return false;

		// Monotone partitioning does not generate overlapping regions.
	}

	// Store the result out.
	for (int i = 0; i < chf.spanCount; ++i)
		chf.spans[i].reg = srcReg[i];

	return true;
}

bool btsGroundBuildBuildLayerRegions(btsGroundBuildContext* ctx, btsGroundBuildCompactHeightfield& chf,
						 const int borderSize, const int minRegionArea)
{
	btsGroundBuildAssert(ctx);

	btsGroundBuildScopedTimer timer(ctx, BTS_GROUND_BUILD_TIMER_BUILD_REGIONS);

	const int w = chf.width;
	const int h = chf.height;
	unsigned short id = 1;
	const auto spanCount = static_cast<std::size_t>(chf.spanCount);

    btsGroundBuildScopedDelete<unsigned short> srcReg(static_cast<unsigned short*>(
        btsGroundBuildAlloc(sizeof(unsigned short) * spanCount, BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!srcReg)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildLayerRegions: Out of memory 'src' (%d).", chf.spanCount);
		return false;
	}
	memset(srcReg, 0, sizeof(unsigned short) * spanCount);

	const int nsweeps = btsGroundBuildMax(chf.width,chf.height);
	const auto sweepCount = static_cast<std::size_t>(nsweeps);
    btsGroundBuildScopedDelete<btsGroundBuildSweepSpan> sweeps(
        static_cast<btsGroundBuildSweepSpan*>(btsGroundBuildAlloc(
            sizeof(btsGroundBuildSweepSpan) * sweepCount, BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!sweeps)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildLayerRegions: Out of memory 'sweeps' (%d).", nsweeps);
		return false;
	}


	// Mark border regions.
	if (borderSize > 0)
	{
		// Make sure border will not overflow.
		const int bw = btsGroundBuildMin(w, borderSize);
		const int bh = btsGroundBuildMin(h, borderSize);
		// Paint regions
		paintRectRegion(0, bw, 0, h, id|BTS_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
		paintRectRegion(w-bw, w, 0, h, id|BTS_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
		paintRectRegion(0, w, 0, bh, id|BTS_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
		paintRectRegion(0, w, h-bh, h, id|BTS_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
	}

	chf.borderSize = borderSize;

	btsGroundBuildTempVector<int> prev(256);

	// Sweep one line at a time.
	for (int y = borderSize; y < h-borderSize; ++y)
	{
		// Collect spans from this row.
		prev.resize(id+1);
		memset(&prev[0],0,sizeof(int)*id);
		unsigned short rid = 1;

		for (int x = borderSize; x < w-borderSize; ++x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];

			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const btsGroundBuildCompactSpan& s = chf.spans[i];
				if (chf.areas[i] == BTS_GROUND_BUILD_NULL_AREA) continue;

				// -x
				unsigned short previd = 0;
				if (btsGroundBuildGetCon(s, 0) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					const int ax = x + btsGroundBuildGetDirOffsetX(0);
					const int ay = y + btsGroundBuildGetDirOffsetY(0);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, 0);
					if ((srcReg[ai] & BTS_GROUND_BUILD_BORDER_REG) == 0 && chf.areas[i] == chf.areas[ai])
						previd = srcReg[ai];
				}

				if (!previd)
				{
					previd = rid++;
					sweeps[previd].rid = previd;
					sweeps[previd].ns = 0;
					sweeps[previd].nei = 0;
				}

				// -y
				if (btsGroundBuildGetCon(s,3) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					const int ax = x + btsGroundBuildGetDirOffsetX(3);
					const int ay = y + btsGroundBuildGetDirOffsetY(3);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, 3);
					if (srcReg[ai] && (srcReg[ai] & BTS_GROUND_BUILD_BORDER_REG) == 0 && chf.areas[i] == chf.areas[ai])
					{
						unsigned short nr = srcReg[ai];
						if (!sweeps[previd].nei || sweeps[previd].nei == nr)
						{
							sweeps[previd].nei = nr;
							sweeps[previd].ns++;
							prev[nr]++;
						}
						else
						{
							sweeps[previd].nei = BTS_GROUND_BUILD_NULL_NEI;
						}
					}
				}

				srcReg[i] = previd;
			}
		}

		// Create unique ID.
		for (int i = 1; i < rid; ++i)
		{
            if (sweeps[i].nei != BTS_GROUND_BUILD_NULL_NEI && sweeps[i].nei != 0
                && prev[sweeps[i].nei] == static_cast<int>(sweeps[i].ns)) {
                sweeps[i].id = sweeps[i].nei;
            } else {
                sweeps[i].id = id++;
            }
        }

		// Remap IDs
		for (int x = borderSize; x < w-borderSize; ++x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];

			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				if (srcReg[i] > 0 && srcReg[i] < rid)
					srcReg[i] = sweeps[srcReg[i]].id;
			}
		}
	}


	{
		btsGroundBuildScopedTimer timerFilter(ctx, BTS_GROUND_BUILD_TIMER_BUILD_REGIONS_FILTER);

		// Merge monotone regions to layers and remove small regions.
		chf.maxRegions = id;
		if (!btsGroundBuildRegionsInternal::mergeAndFilterLayerRegions(
		        ctx, minRegionArea, chf.maxRegions, chf, srcReg))
			return false;
	}


	// Store the result out.
	for (int i = 0; i < chf.spanCount; ++i)
		chf.spans[i].reg = srcReg[i];

	return true;
}
