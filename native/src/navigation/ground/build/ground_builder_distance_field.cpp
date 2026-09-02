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
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_assertions.h"

namespace
{

void calculateDistanceField(btsGroundBuildCompactHeightfield& chf, unsigned short* src, unsigned short& maxDist)
{
	const int w = chf.width;
	const int h = chf.height;

	// Init distance and points.
	for (int i = 0; i < chf.spanCount; ++i)
		src[i] = 0xffff;

	// Mark boundary cells.
	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const btsGroundBuildCompactSpan& s = chf.spans[i];
				const unsigned char area = chf.areas[i];

				int nc = 0;
				for (int dir = 0; dir < 4; ++dir)
				{
					if (btsGroundBuildGetCon(s, dir) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int ax = x + btsGroundBuildGetDirOffsetX(dir);
						const int ay = y + btsGroundBuildGetDirOffsetY(dir);
						const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, dir);
						if (area == chf.areas[ai])
							nc++;
					}
				}
				if (nc != 4)
					src[i] = 0;
			}
		}
	}


	// Pass 1
	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const btsGroundBuildCompactSpan& s = chf.spans[i];

				if (btsGroundBuildGetCon(s, 0) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					// (-1,0)
					const int ax = x + btsGroundBuildGetDirOffsetX(0);
					const int ay = y + btsGroundBuildGetDirOffsetY(0);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, 0);
					const btsGroundBuildCompactSpan& as = chf.spans[ai];
					if (src[ai]+2 < src[i])
						src[i] = src[ai]+2;

					// (-1,-1)
					if (btsGroundBuildGetCon(as, 3) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int aax = ax + btsGroundBuildGetDirOffsetX(3);
						const int aay = ay + btsGroundBuildGetDirOffsetY(3);
						const int aai = static_cast<int>(chf.cells[aax+aay*w].index) + btsGroundBuildGetCon(as, 3);
						if (src[aai]+3 < src[i])
							src[i] = src[aai]+3;
					}
				}
				if (btsGroundBuildGetCon(s, 3) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					// (0,-1)
					const int ax = x + btsGroundBuildGetDirOffsetX(3);
					const int ay = y + btsGroundBuildGetDirOffsetY(3);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, 3);
					const btsGroundBuildCompactSpan& as = chf.spans[ai];
					if (src[ai]+2 < src[i])
						src[i] = src[ai]+2;

					// (1,-1)
					if (btsGroundBuildGetCon(as, 2) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int aax = ax + btsGroundBuildGetDirOffsetX(2);
						const int aay = ay + btsGroundBuildGetDirOffsetY(2);
						const int aai = static_cast<int>(chf.cells[aax+aay*w].index) + btsGroundBuildGetCon(as, 2);
						if (src[aai]+3 < src[i])
							src[i] = src[aai]+3;
					}
				}
			}
		}
	}

	// Pass 2
	for (int y = h-1; y >= 0; --y)
	{
		for (int x = w-1; x >= 0; --x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const btsGroundBuildCompactSpan& s = chf.spans[i];

				if (btsGroundBuildGetCon(s, 2) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					// (1,0)
					const int ax = x + btsGroundBuildGetDirOffsetX(2);
					const int ay = y + btsGroundBuildGetDirOffsetY(2);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, 2);
					const btsGroundBuildCompactSpan& as = chf.spans[ai];
					if (src[ai]+2 < src[i])
						src[i] = src[ai]+2;

					// (1,1)
					if (btsGroundBuildGetCon(as, 1) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int aax = ax + btsGroundBuildGetDirOffsetX(1);
						const int aay = ay + btsGroundBuildGetDirOffsetY(1);
						const int aai = static_cast<int>(chf.cells[aax+aay*w].index) + btsGroundBuildGetCon(as, 1);
						if (src[aai]+3 < src[i])
							src[i] = src[aai]+3;
					}
				}
				if (btsGroundBuildGetCon(s, 1) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					// (0,1)
					const int ax = x + btsGroundBuildGetDirOffsetX(1);
					const int ay = y + btsGroundBuildGetDirOffsetY(1);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, 1);
					const btsGroundBuildCompactSpan& as = chf.spans[ai];
					if (src[ai]+2 < src[i])
						src[i] = src[ai]+2;

					// (-1,1)
					if (btsGroundBuildGetCon(as, 0) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int aax = ax + btsGroundBuildGetDirOffsetX(0);
						const int aay = ay + btsGroundBuildGetDirOffsetY(0);
						const int aai = static_cast<int>(chf.cells[aax+aay*w].index) + btsGroundBuildGetCon(as, 0);
						if (src[aai]+3 < src[i])
							src[i] = src[aai]+3;
					}
				}
			}
		}
	}

	maxDist = 0;
	for (int i = 0; i < chf.spanCount; ++i)
		maxDist = btsGroundBuildMax(src[i], maxDist);

}

unsigned short* boxBlur(btsGroundBuildCompactHeightfield& chf, int thr,
							   unsigned short* src, unsigned short* dst)
{
	const int w = chf.width;
	const int h = chf.height;

	thr *= 2;

	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const btsGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const btsGroundBuildCompactSpan& s = chf.spans[i];
				const unsigned short cd = src[i];
				if (cd <= thr)
				{
					dst[i] = cd;
					continue;
				}

				int d = static_cast<int>(cd);
				for (int dir = 0; dir < 4; ++dir)
				{
					if (btsGroundBuildGetCon(s, dir) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int ax = x + btsGroundBuildGetDirOffsetX(dir);
						const int ay = y + btsGroundBuildGetDirOffsetY(dir);
						const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + btsGroundBuildGetCon(s, dir);
						d += static_cast<int>(src[ai]);

						const btsGroundBuildCompactSpan& as = chf.spans[ai];
						const int dir2 = (dir+1) & 0x3;
						if (btsGroundBuildGetCon(as, dir2) != BTS_GROUND_BUILD_NOT_CONNECTED)
						{
							const int ax2 = ax + btsGroundBuildGetDirOffsetX(dir2);
							const int ay2 = ay + btsGroundBuildGetDirOffsetY(dir2);
							const int ai2 = static_cast<int>(chf.cells[ax2+ay2*w].index) + btsGroundBuildGetCon(as, dir2);
							d += static_cast<int>(src[ai2]);
						}
						else
						{
							d += cd;
						}
					}
					else
					{
						d += cd*2;
					}
				}
				dst[i] = static_cast<unsigned short>((d+5)/9);
			}
		}
	}
	return dst;
}

}  // namespace


/// @par
///
/// This is usually the second to the last step in creating a fully built
/// compact heightfield.  This step is required before regions are built
/// using #btsGroundBuildBuildRegions or #btsGroundBuildBuildRegionsMonotone.
///
/// After this step, the distance data is available via the btsGroundBuildCompactHeightfield::maxDistance
/// and btsGroundBuildCompactHeightfield::dist fields.
///
/// @see btsGroundBuildCompactHeightfield, btsGroundBuildBuildRegions, btsGroundBuildBuildRegionsMonotone
bool btsGroundBuildBuildDistanceField(btsGroundBuildContext* ctx, btsGroundBuildCompactHeightfield& chf)
{
	btsGroundBuildAssert(ctx);

	btsGroundBuildScopedTimer timer(ctx, BTS_GROUND_BUILD_TIMER_BUILD_DISTANCEFIELD);

	if (chf.dist)
	{
		btsGroundBuildFree(chf.dist);
		chf.dist = nullptr;
	}

	const auto spanCount = static_cast<std::size_t>(chf.spanCount);
	unsigned short* src = static_cast<unsigned short*>(btsGroundBuildAlloc(
	    sizeof(unsigned short) * spanCount, BTS_GROUND_BUILD_ALLOC_TEMP));
	if (!src)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildDistanceField: Out of memory 'src' (%d).", chf.spanCount);
		return false;
	}
	unsigned short* dst = static_cast<unsigned short*>(btsGroundBuildAlloc(
	    sizeof(unsigned short) * spanCount, BTS_GROUND_BUILD_ALLOC_TEMP));
	if (!dst)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildDistanceField: Out of memory 'dst' (%d).", chf.spanCount);
		btsGroundBuildFree(src);
		return false;
	}

	unsigned short maxDist = 0;

	{
		btsGroundBuildScopedTimer timerDist(ctx, BTS_GROUND_BUILD_TIMER_BUILD_DISTANCEFIELD_DIST);

		calculateDistanceField(chf, src, maxDist);
		chf.maxDistance = maxDist;
	}

	{
		btsGroundBuildScopedTimer timerBlur(ctx, BTS_GROUND_BUILD_TIMER_BUILD_DISTANCEFIELD_BLUR);

		// Blur
		if (boxBlur(chf, 1, src, dst) != src)
			btsGroundBuildSwap(src, dst);

		// Store distance.
		chf.dist = src;
	}

	btsGroundBuildFree(dst);

	return true;
}
