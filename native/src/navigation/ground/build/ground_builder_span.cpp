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
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_axis_aligned_rasterization.h"
#include "ground_builder_span.h"

namespace
{

rgnGroundBuildSpan* allocateSpan(rgnGroundBuildHeightfield& heightfield)
{
	if (heightfield.freelist == nullptr || heightfield.freelist->next == nullptr)
	{
		auto* const spanPool = static_cast<rgnGroundBuildSpanPool*>(
			rgnGroundBuildAlloc(sizeof(rgnGroundBuildSpanPool), RGN_GROUND_BUILD_ALLOC_PERM));
		if (spanPool == nullptr)
			return nullptr;

		spanPool->next = heightfield.pools;
		heightfield.pools = spanPool;
		rgnGroundBuildSpan* freeList = heightfield.freelist;
		rgnGroundBuildSpan* const head = &spanPool->items[0];
		rgnGroundBuildSpan* iterator = &spanPool->items[RGN_GROUND_BUILD_SPANS_PER_POOL];
		do
		{
			--iterator;
			iterator->next = freeList;
			freeList = iterator;
		}
		while (iterator != head);
		heightfield.freelist = iterator;
	}

	rgnGroundBuildSpan* const span = heightfield.freelist;
	heightfield.freelist = heightfield.freelist->next;
	return span;
}

void releaseSpan(rgnGroundBuildHeightfield& heightfield, rgnGroundBuildSpan& span) noexcept
{
	span.next = heightfield.freelist;
	heightfield.freelist = &span;
}

} // namespace

bool rgnGroundBuildAddSpanUnchecked(rgnGroundBuildHeightfield& heightfield,
	const int x,
	const int z,
	const unsigned short minimumHeight,
	const unsigned short maximumHeight,
	const unsigned char area,
	const int mergeThreshold)
{
	const int columnIndex = x + z * heightfield.width;
	rgnGroundBuildSpan* const onlySpan = heightfield.spans[columnIndex];
	if (onlySpan != nullptr && onlySpan->next == nullptr
		&& onlySpan->smin <= maximumHeight && onlySpan->smax >= minimumHeight)
	{
		const auto oldMinimum = onlySpan->smin;
		const auto oldMaximum = onlySpan->smax;
		const auto mergedMaximum = rgnGroundBuildMax(oldMaximum, maximumHeight);
		auto mergedArea = area;
		if (rgnGroundBuildAbs(static_cast<int>(mergedMaximum) - static_cast<int>(oldMaximum))
			<= mergeThreshold)
		{
			mergedArea = rgnGroundBuildMax(mergedArea, onlySpan->area);
		}
		onlySpan->smin = rgnGroundBuildMin(oldMinimum, minimumHeight);
		onlySpan->smax = mergedMaximum;
		onlySpan->area = mergedArea;
		return true;
	}

	rgnGroundBuildSpan* const newSpan = allocateSpan(heightfield);
	if (newSpan == nullptr)
		return false;
	newSpan->smin = minimumHeight;
	newSpan->smax = maximumHeight;
	newSpan->area = area;
	newSpan->next = nullptr;

	rgnGroundBuildSpan* previousSpan = nullptr;
	rgnGroundBuildSpan* currentSpan = heightfield.spans[columnIndex];
	while (currentSpan != nullptr)
	{
		if (currentSpan->smin > newSpan->smax)
			break;
		if (currentSpan->smax < newSpan->smin)
		{
			previousSpan = currentSpan;
			currentSpan = currentSpan->next;
			continue;
		}

		newSpan->smin = rgnGroundBuildMin(newSpan->smin, currentSpan->smin);
		newSpan->smax = rgnGroundBuildMax(newSpan->smax, currentSpan->smax);
		if (rgnGroundBuildAbs(static_cast<int>(newSpan->smax) - static_cast<int>(currentSpan->smax))
			<= mergeThreshold)
		{
			newSpan->area = rgnGroundBuildMax(newSpan->area, currentSpan->area);
		}

		rgnGroundBuildSpan* const next = currentSpan->next;
		releaseSpan(heightfield, *currentSpan);
		if (previousSpan != nullptr)
			previousSpan->next = next;
		else
			heightfield.spans[columnIndex] = next;
		currentSpan = next;
	}

	if (previousSpan != nullptr)
	{
		newSpan->next = previousSpan->next;
		previousSpan->next = newSpan;
	}
	else
	{
		newSpan->next = heightfield.spans[columnIndex];
		heightfield.spans[columnIndex] = newSpan;
	}
	return true;
}

bool rgnGroundBuildAddSpanRectangleUnchecked(rgnGroundBuildHeightfield& heightfield,
	const int minimumX,
	const int maximumX,
	const int minimumZ,
	const int maximumZ,
	const unsigned short minimumHeight,
	const unsigned short maximumHeight,
	const unsigned char area,
	const int mergeThreshold)
{
	for (int z = minimumZ; z <= maximumZ; ++z)
		for (int x = minimumX; x <= maximumX; ++x)
			if (!rgnGroundBuildAddSpanUnchecked(
				heightfield, x, z, minimumHeight, maximumHeight, area, mergeThreshold))
				return false;
	return true;
}

bool rgnGroundBuildAddSpan(rgnGroundBuildContext* context,
	rgnGroundBuildHeightfield& heightfield,
	const int x,
	const int z,
	const unsigned short spanMinimum,
	const unsigned short spanMaximum,
	const unsigned char area,
	const int mergeThreshold)
{
	if (context == nullptr)
		return false;
	if (spanMinimum >= spanMaximum)
	{
		context->log(RGN_GROUND_BUILD_LOG_WARNING,
			"rgnGroundBuildAddSpan: adding a span with zero or negative size; ignored.");
		return true;
	}
	if (!rgnGroundBuildAddSpanUnchecked(
			heightfield, x, z, spanMinimum, spanMaximum, area, mergeThreshold))
	{
		context->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildAddSpan: out of memory.");
		return false;
	}
	return true;
}
