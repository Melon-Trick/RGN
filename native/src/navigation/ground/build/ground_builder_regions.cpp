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
#include <limits>
#include <type_traits>
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_assertions.h"
#include "ground_builder_regions_internal.h"

namespace rgnGroundBuildRegionsInternal
{
void paintRectRegion(int minx, int maxx, int miny, int maxy, unsigned short regId,
							rgnGroundBuildCompactHeightfield& chf, unsigned short* srcReg)
{
	const int w = chf.width;
	for (int y = miny; y < maxy; ++y)
	{
		for (int x = minx; x < maxx; ++x)
		{
			const rgnGroundBuildCompactCell& c = chf.cells[x+y*w];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				if (chf.areas[i] != RGN_GROUND_BUILD_NULL_AREA)
					srcReg[i] = regId;
			}
		}
	}
}
}  // namespace rgnGroundBuildRegionsInternal

namespace
{



constexpr unsigned short RGN_GROUND_BUILD_NULL_NEI = 0xffff;

struct rgnGroundBuildSweepSpan
{
	unsigned short rid{};	// row id
	unsigned short id{};	// region id
	unsigned short ns{};	// number samples
	unsigned short nei{};	// neighbour id
};

// Row-local workspace, shared by both sweep policies. Preserve the original
// initial allocation; grow geometrically only when actual IDs require it. For
// initial capacity k and maximum required entries r: O(k+r) allocated/copied
// elements over this call, O(max(k,r)) retained scratch and at most old+new blocks
// during growth; no world-level retention. Allocation/free callbacks and element
// construction costs are excluded. All elements are initialized before copying.
// This fixes a capacity bound, not a measured CPU optimization. reserve() reports
// refusal; resize() is called only within admitted capacity, so it cannot allocate.
template <class T>
bool ensureRowWorkspace(rgnGroundBuildTempVector<T>& workspace,
                        rgnGroundBuildSizeType required) {
    static_assert(std::is_trivially_copyable_v<T>);
    constexpr auto maximum = RGN_GROUND_BUILD_SIZE_MAX
                             / static_cast<rgnGroundBuildSizeType>(sizeof(T));
    if (required < 0 || required > maximum)
        return false;
    if (required <= workspace.size())
        return true;
    if (required > workspace.capacity()) {
        const auto doubled = workspace.capacity() > maximum / 2
                                 ? maximum : workspace.capacity() * 2;
        if (!workspace.reserve(rgnGroundBuildMax(required, doubled)))
            return false;
    }
    workspace.resize(required, T{});
    return true;
}

enum class RegionPartition { monotone, layers };

// Both policies assign the same row-sweep IDs. Share the scratch allocation,
// border painting and scan order; only the final region filter differs.
// Scratch lifetime, failure logging and publication of span IDs stay inside this call.
bool buildSweptRegions(rgnGroundBuildContext* ctx, rgnGroundBuildCompactHeightfield& chf,
                       int borderSize, std::int64_t minRegionArea, std::int64_t mergeRegionArea,
                       RegionPartition partition)
{
	rgnGroundBuildAssert(ctx);
    const char* operation = partition == RegionPartition::monotone
                                ? "rgnGroundBuildBuildRegionsMonotone"
                                : "rgnGroundBuildBuildLayerRegions";

	rgnGroundBuildScopedTimer timer(ctx, RGN_GROUND_BUILD_TIMER_BUILD_REGIONS);

	const int w = chf.width;
	const int h = chf.height;
	unsigned short id = 1;
	const auto spanCount = static_cast<std::size_t>(chf.spanCount);

    rgnGroundBuildScopedDelete<unsigned short> srcReg(static_cast<unsigned short*>(
        rgnGroundBuildAlloc(sizeof(unsigned short) * spanCount, RGN_GROUND_BUILD_ALLOC_TEMP)));
    if (!srcReg)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "%s: Out of memory 'src' (%d).", operation, chf.spanCount);
		return false;
	}
	memset(srcReg, 0, sizeof(unsigned short) * spanCount);

	const int nsweeps = rgnGroundBuildMax(chf.width,chf.height);
    rgnGroundBuildTempVector<rgnGroundBuildSweepSpan> sweeps;
    if (!sweeps.reserve(nsweeps))
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "%s: Out of memory 'sweeps' (%d).", operation, nsweeps);
		return false;
	}


	// Mark border regions.
	if (borderSize > 0)
	{
		// Make sure border will not overflow.
		const int bw = rgnGroundBuildMin(w, borderSize);
		const int bh = rgnGroundBuildMin(h, borderSize);
		// Paint regions
		rgnGroundBuildRegionsInternal::paintRectRegion(0, bw, 0, h, id|RGN_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
		rgnGroundBuildRegionsInternal::paintRectRegion(w-bw, w, 0, h, id|RGN_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
		rgnGroundBuildRegionsInternal::paintRectRegion(0, w, 0, bh, id|RGN_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
		rgnGroundBuildRegionsInternal::paintRectRegion(0, w, h-bh, h, id|RGN_GROUND_BUILD_BORDER_REG, chf, srcReg); id++;
	}

	chf.borderSize = borderSize;

    rgnGroundBuildTempVector<int> prev;
    // Preserve the historical initial scratch capacity; this is not a navigation
    // setting. Checked reservation also keeps allocation refusal out of resize().
    constexpr int initialPreviousRegionCapacity = 256;
    if (!ensureRowWorkspace(prev, initialPreviousRegionCapacity)) {
        return false;
    }

	// Sweep one line at a time.
	for (int y = borderSize; y < h-borderSize; ++y)
	{
		// Collect spans from this row.
        if (!ensureRowWorkspace(prev, id + 1)) {
            return false;
        }
		memset(&prev[0],0,sizeof(int)*id);
		unsigned short rid = 1;

		for (int x = borderSize; x < w-borderSize; ++x)
		{
			const rgnGroundBuildCompactCell& c = chf.cells[x+y*w];

			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				const rgnGroundBuildCompactSpan& s = chf.spans[i];
				if (chf.areas[i] == RGN_GROUND_BUILD_NULL_AREA) continue;

				// -x
				unsigned short previd = 0;
				if (rgnGroundBuildGetCon(s, 0) != RGN_GROUND_BUILD_NOT_CONNECTED)
				{
					const int ax = x + rgnGroundBuildGetDirOffsetX(0);
					const int ay = y + rgnGroundBuildGetDirOffsetZ(0);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(s, 0);
					if ((srcReg[ai] & RGN_GROUND_BUILD_BORDER_REG) == 0 && chf.areas[i] == chf.areas[ai])
						previd = srcReg[ai];
				}

				if (!previd)
				{
                    // Zero is null and the high bit tags border regions. Never
                    // alias either identity or index beyond the actual workspace.
                    if (rid >= RGN_GROUND_BUILD_BORDER_REG
                        || !ensureRowWorkspace(sweeps, rid + 1)) {
                        return false;
                    }
                    previd = rid++;
                    sweeps[previd].rid = previd;
					sweeps[previd].ns = 0;
					sweeps[previd].nei = 0;
				}

				// -y
				if (rgnGroundBuildGetCon(s,3) != RGN_GROUND_BUILD_NOT_CONNECTED)
				{
					const int ax = x + rgnGroundBuildGetDirOffsetX(3);
					const int ay = y + rgnGroundBuildGetDirOffsetZ(3);
					const int ai = static_cast<int>(chf.cells[ax+ay*w].index) + rgnGroundBuildGetCon(s, 3);
					if (srcReg[ai] && (srcReg[ai] & RGN_GROUND_BUILD_BORDER_REG) == 0 && chf.areas[i] == chf.areas[ai])
					{
						unsigned short nr = srcReg[ai];
						if (!sweeps[previd].nei || sweeps[previd].nei == nr)
						{
							sweeps[previd].nei = nr;
	                        if (sweeps[previd].ns == std::numeric_limits<unsigned short>::max()) {
                            return false;
                        }
                        sweeps[previd].ns++;
							prev[nr]++;
						}
						else
						{
							sweeps[previd].nei = RGN_GROUND_BUILD_NULL_NEI;
						}
					}
				}

				srcReg[i] = previd;
			}
		}

		// Create unique ID.
		for (int i = 1; i < rid; ++i)
		{
            if (sweeps[i].nei != RGN_GROUND_BUILD_NULL_NEI && sweeps[i].nei != 0
                && prev[sweeps[i].nei] == static_cast<int>(sweeps[i].ns)) {
                sweeps[i].id = sweeps[i].nei;
            } else {
                if (id >= RGN_GROUND_BUILD_BORDER_REG) {
                    return false;
                }
                sweeps[i].id = id++;
            }
        }

		// Remap IDs
		for (int x = borderSize; x < w-borderSize; ++x)
		{
			const rgnGroundBuildCompactCell& c = chf.cells[x+y*w];

			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni; ++i)
			{
				if (srcReg[i] > 0 && srcReg[i] < rid)
					srcReg[i] = sweeps[srcReg[i]].id;
			}
		}
	}


	{
		rgnGroundBuildScopedTimer timerFilter(ctx, RGN_GROUND_BUILD_TIMER_BUILD_REGIONS_FILTER);

        chf.maxRegions = id;
        if (partition == RegionPartition::monotone) {
            // Monotone regions use adjacency/area merging and cannot overlap.
            rgnGroundBuildTempVector<int> overlaps;
            if (!rgnGroundBuildRegionsInternal::mergeAndFilterRegions(
                    ctx, minRegionArea, mergeRegionArea, chf.maxRegions, chf, srcReg, overlaps))
                return false;
        } else {
            // Layers use their separate vertical-overlap-aware filter.
            if (!rgnGroundBuildRegionsInternal::mergeAndFilterLayerRegions(
                    ctx, minRegionArea, chf.maxRegions, chf, srcReg))
                return false;
        }
	}

	// Store the result out.
	for (int i = 0; i < chf.spanCount; ++i)
		chf.spans[i].reg = srcReg[i];

	return true;
}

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
/// See the #rgnGroundBuildConfig documentation for more information on the configuration parameters.
///
/// The region data will be available via the rgnGroundBuildCompactHeightfield::maxRegions
/// and rgnGroundBuildCompactSpan::reg fields.
///
/// @warning The distance field must be created using #rgnGroundBuildBuildDistanceField before attempting to build regions.
///
/// @see rgnGroundBuildCompactHeightfield, rgnGroundBuildCompactSpan, rgnGroundBuildBuildDistanceField, rgnGroundBuildBuildRegionsMonotone, rgnGroundBuildConfig
bool rgnGroundBuildBuildRegionsMonotone(rgnGroundBuildContext* ctx, rgnGroundBuildCompactHeightfield& chf,
							const int borderSize, const std::int64_t minRegionArea, const std::int64_t mergeRegionArea)
{
    return buildSweptRegions(ctx, chf, borderSize, minRegionArea, mergeRegionArea,
                             RegionPartition::monotone);
}

bool rgnGroundBuildBuildLayerRegions(rgnGroundBuildContext* ctx, rgnGroundBuildCompactHeightfield& chf,
						 const int borderSize, const std::int64_t minRegionArea)
{
    return buildSweptRegions(ctx, chf, borderSize, minRegionArea, 0, RegionPartition::layers);
}
