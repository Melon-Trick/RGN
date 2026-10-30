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
#include <cstddef>
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_assertions.h"

namespace
{

void calculateDistanceField(rgnGroundBuildCompactHeightfield& chf, unsigned short* src, unsigned short& maxDist)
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
			const rgnGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const rgnGroundBuildCompactSpan& s = chf.spans[i];
				const unsigned char area = chf.areas[i];

				int nc = 0;
				for (int dir = 0; dir < 4; ++dir)
				{
					if (rgnGroundBuildGetCon(s, dir) != RGN_GROUND_BUILD_NOT_CONNECTED)
					{
						const int ax = x + rgnGroundBuildGetDirOffsetX(dir);
						const int ay = y + rgnGroundBuildGetDirOffsetZ(dir);
						const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(s, dir);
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
			const rgnGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const rgnGroundBuildCompactSpan& s = chf.spans[i];

				if (rgnGroundBuildGetCon(s, 0) != RGN_GROUND_BUILD_NOT_CONNECTED)
				{
					// (-1,0)
					const int ax = x + rgnGroundBuildGetDirOffsetX(0);
					const int ay = y + rgnGroundBuildGetDirOffsetZ(0);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(s, 0);
					const rgnGroundBuildCompactSpan& as = chf.spans[ai];
					if (src[ai]+2 < src[i])
						src[i] = src[ai]+2;

					// (-1,-1)
					if (rgnGroundBuildGetCon(as, 3) != RGN_GROUND_BUILD_NOT_CONNECTED)
					{
						const int aax = ax + rgnGroundBuildGetDirOffsetX(3);
						const int aay = ay + rgnGroundBuildGetDirOffsetZ(3);
						const int aai = static_cast<int>(chf.cells[aax+aay*w].index) + rgnGroundBuildGetCon(as, 3);
						if (src[aai]+3 < src[i])
							src[i] = src[aai]+3;
					}
				}
				if (rgnGroundBuildGetCon(s, 3) != RGN_GROUND_BUILD_NOT_CONNECTED)
				{
					// (0,-1)
					const int ax = x + rgnGroundBuildGetDirOffsetX(3);
					const int ay = y + rgnGroundBuildGetDirOffsetZ(3);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(s, 3);
					const rgnGroundBuildCompactSpan& as = chf.spans[ai];
					if (src[ai]+2 < src[i])
						src[i] = src[ai]+2;

					// (1,-1)
					if (rgnGroundBuildGetCon(as, 2) != RGN_GROUND_BUILD_NOT_CONNECTED)
					{
						const int aax = ax + rgnGroundBuildGetDirOffsetX(2);
						const int aay = ay + rgnGroundBuildGetDirOffsetZ(2);
						const int aai = static_cast<int>(chf.cells[aax+aay*w].index) + rgnGroundBuildGetCon(as, 2);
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
			const rgnGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const rgnGroundBuildCompactSpan& s = chf.spans[i];

				if (rgnGroundBuildGetCon(s, 2) != RGN_GROUND_BUILD_NOT_CONNECTED)
				{
					// (1,0)
					const int ax = x + rgnGroundBuildGetDirOffsetX(2);
					const int ay = y + rgnGroundBuildGetDirOffsetZ(2);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(s, 2);
					const rgnGroundBuildCompactSpan& as = chf.spans[ai];
					if (src[ai]+2 < src[i])
						src[i] = src[ai]+2;

					// (1,1)
					if (rgnGroundBuildGetCon(as, 1) != RGN_GROUND_BUILD_NOT_CONNECTED)
					{
						const int aax = ax + rgnGroundBuildGetDirOffsetX(1);
						const int aay = ay + rgnGroundBuildGetDirOffsetZ(1);
						const int aai = static_cast<int>(chf.cells[aax+aay*w].index) + rgnGroundBuildGetCon(as, 1);
						if (src[aai]+3 < src[i])
							src[i] = src[aai]+3;
					}
				}
				if (rgnGroundBuildGetCon(s, 1) != RGN_GROUND_BUILD_NOT_CONNECTED)
				{
					// (0,1)
					const int ax = x + rgnGroundBuildGetDirOffsetX(1);
					const int ay = y + rgnGroundBuildGetDirOffsetZ(1);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(s, 1);
					const rgnGroundBuildCompactSpan& as = chf.spans[ai];
					if (src[ai]+2 < src[i])
						src[i] = src[ai]+2;

					// (-1,1)
					if (rgnGroundBuildGetCon(as, 0) != RGN_GROUND_BUILD_NOT_CONNECTED)
					{
						const int aax = ax + rgnGroundBuildGetDirOffsetX(0);
						const int aay = ay + rgnGroundBuildGetDirOffsetZ(0);
						const int aai = static_cast<int>(chf.cells[aax+aay*w].index) + rgnGroundBuildGetCon(as, 0);
						if (src[aai]+3 < src[i])
							src[i] = src[aai]+3;
					}
				}
			}
		}
	}

	maxDist = 0;
	for (int i = 0; i < chf.spanCount; ++i)
		maxDist = rgnGroundBuildMax(src[i], maxDist);

}

unsigned short* boxBlur(rgnGroundBuildCompactHeightfield& chf, int thr,
							   unsigned short* src, unsigned short* dst)
{
	const int w = chf.width;
	const int h = chf.height;

	thr *= 2;

	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const rgnGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const rgnGroundBuildCompactSpan& s = chf.spans[i];
				const unsigned short cd = src[i];
				if (cd <= thr)
				{
					dst[i] = cd;
					continue;
				}

				int d = static_cast<int>(cd);
				for (int dir = 0; dir < 4; ++dir)
				{
					if (rgnGroundBuildGetCon(s, dir) != RGN_GROUND_BUILD_NOT_CONNECTED)
					{
						const int ax = x + rgnGroundBuildGetDirOffsetX(dir);
						const int ay = y + rgnGroundBuildGetDirOffsetZ(dir);
						const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(s, dir);
						d += static_cast<int>(src[ai]);

						const rgnGroundBuildCompactSpan& as = chf.spans[ai];
						const int dir2 = (dir+1) & 0x3;
						if (rgnGroundBuildGetCon(as, dir2) != RGN_GROUND_BUILD_NOT_CONNECTED)
						{
							const int ax2 = ax + rgnGroundBuildGetDirOffsetX(dir2);
							const int ay2 = ay + rgnGroundBuildGetDirOffsetZ(dir2);
							const int ai2 = static_cast<int>(chf.cells[ax2+ay2*w].index) + rgnGroundBuildGetCon(as, dir2);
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
/// using #rgnGroundBuildBuildRegions or #rgnGroundBuildBuildRegionsMonotone.
///
/// After this step, the distance data is available via the rgnGroundBuildCompactHeightfield::maxDistance
/// and rgnGroundBuildCompactHeightfield::dist fields.
///
/// @see rgnGroundBuildCompactHeightfield, rgnGroundBuildBuildRegions, rgnGroundBuildBuildRegionsMonotone
bool rgnGroundBuildBuildDistanceField(rgnGroundBuildContext* ctx, rgnGroundBuildCompactHeightfield& chf)
{
	rgnGroundBuildAssert(ctx);

	rgnGroundBuildScopedTimer timer(ctx, RGN_GROUND_BUILD_TIMER_BUILD_DISTANCEFIELD);

	if (chf.dist)
	{
		rgnGroundBuildFree(chf.dist);
		chf.dist = nullptr;
	}

	const auto spanCount = static_cast<std::size_t>(chf.spanCount);
	unsigned short* src = static_cast<unsigned short*>(rgnGroundBuildAlloc(
	    sizeof(unsigned short) * spanCount, RGN_GROUND_BUILD_ALLOC_TEMP));
	if (!src)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildDistanceField: Out of memory 'src' (%d).", chf.spanCount);
		return false;
	}
	unsigned short* dst = static_cast<unsigned short*>(rgnGroundBuildAlloc(
	    sizeof(unsigned short) * spanCount, RGN_GROUND_BUILD_ALLOC_TEMP));
	if (!dst)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildDistanceField: Out of memory 'dst' (%d).", chf.spanCount);
		rgnGroundBuildFree(src);
		return false;
	}

	unsigned short maxDist = 0;

	{
		rgnGroundBuildScopedTimer timerDist(ctx, RGN_GROUND_BUILD_TIMER_BUILD_DISTANCEFIELD_DIST);

		calculateDistanceField(chf, src, maxDist);
		chf.maxDistance = maxDist;
	}

	{
		rgnGroundBuildScopedTimer timerBlur(ctx, RGN_GROUND_BUILD_TIMER_BUILD_DISTANCEFIELD_BLUR);

		// Blur
		if (boxBlur(chf, 1, src, dst) != src)
			rgnGroundBuildSwap(src, dst);

		// Store distance.
		chf.dist = src;
	}

	rgnGroundBuildFree(dst);

	return true;
}
