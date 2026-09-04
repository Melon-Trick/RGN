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
#include "ground_builder_assertions.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace
{
/// Allocates and constructs an object of the given type, returning a pointer.
/// @param[in]		allocLifetime	Allocation lifetime hint
template<typename T>
T* btsGroundBuildNew(const btsGroundBuildAllocHint allocLifetime)
{
	T* ptr = static_cast<T*>(btsGroundBuildAlloc(sizeof(T), allocLifetime));
	if (!ptr)
		return nullptr;
	::new(btsGroundBuildNewTag(), static_cast<void*>(ptr)) T();
	return ptr;
}

/// Destroys and frees an object allocated with btsGroundBuildNew.
/// @param[in]     ptr    The object pointer to delete.
template<typename T>
void btsGroundBuildDelete(T* ptr)
{
	if (ptr)
	{
		ptr->~T();
		btsGroundBuildFree(static_cast<void*>(ptr));
	}
}

void calcTriNormal(const float* v0, const float* v1, const float* v2, float* faceNormal)
{
	float e0[3]{};
	float e1[3]{};
	btsGroundBuildVsub(e0, v1, v0);
	btsGroundBuildVsub(e1, v2, v0);
	btsGroundBuildVcross(faceNormal, e0, e1);
	if (btsGroundBuildVdot(faceNormal, faceNormal) > 0.0F)
		btsGroundBuildVnormalize(faceNormal);
	else
		faceNormal[0] = faceNormal[1] = faceNormal[2] = 0.0F;
}
} // anonymous namespace

float btsGroundBuildSqrt(float x)
{
	return std::sqrt(x);
}

void btsGroundBuildContext::log(const btsGroundBuildLogCategory category, const char* format, ...)
{
	if (!m_logEnabled)
	{
		return;
	}
	static const int MSG_SIZE = 512;
	char msg[MSG_SIZE];
	va_list argList;
	va_start(argList, format);
	int len = std::vsnprintf(msg, MSG_SIZE, format, argList);
	if (len >= MSG_SIZE)
	{
		len = MSG_SIZE - 1;
		msg[MSG_SIZE - 1] = '\0';

		const char* errorMessage = "Log message was truncated";
		doLog(BTS_GROUND_BUILD_LOG_ERROR, errorMessage, static_cast<int>(std::strlen(errorMessage)));
	}
	va_end(argList);
	doLog(category, msg, len);
}

void btsGroundBuildContext::doResetLog()
{
	// Defined out of line to fix the weak v-tables warning
}

btsGroundBuildHeightfield* btsGroundBuildAllocHeightfield()
{
	return btsGroundBuildNew<btsGroundBuildHeightfield>(BTS_GROUND_BUILD_ALLOC_PERM);
}

void btsGroundBuildFreeHeightField(btsGroundBuildHeightfield* heightfield)
{
	btsGroundBuildDelete(heightfield);
}

btsGroundBuildHeightfield::btsGroundBuildHeightfield()
: width()
, height()
, bmin()
, bmax()
, cs()
, ch()
, spans()
, pools()
, freelist()
{
}

btsGroundBuildHeightfield::~btsGroundBuildHeightfield()
{
	// Delete span array.
	btsGroundBuildFree(static_cast<void*>(spans));
	// Delete span pools.
	while (pools)
	{
		btsGroundBuildSpanPool* next = pools->next;
		btsGroundBuildFree(pools);
		pools = next;
	}
}

btsGroundBuildCompactHeightfield* btsGroundBuildAllocCompactHeightfield()
{
	return btsGroundBuildNew<btsGroundBuildCompactHeightfield>(BTS_GROUND_BUILD_ALLOC_PERM);
}

void btsGroundBuildFreeCompactHeightfield(btsGroundBuildCompactHeightfield* compactHeightfield)
{
	btsGroundBuildDelete(compactHeightfield);
}

btsGroundBuildCompactHeightfield::btsGroundBuildCompactHeightfield()
: width()
, height()
, spanCount()
, walkableHeight()
, walkableClimb()
, borderSize()
, maxDistance()
, maxRegions()
, bmin()
, bmax()
, cs()
, ch()
, cells()
, spans()
, dist()
, areas()
{
}

btsGroundBuildCompactHeightfield::~btsGroundBuildCompactHeightfield()
{
	btsGroundBuildFree(cells);
	btsGroundBuildFree(spans);
	btsGroundBuildFree(dist);
	btsGroundBuildFree(areas);
}

btsGroundBuildHeightfieldLayerSet* btsGroundBuildAllocHeightfieldLayerSet()
{
	return btsGroundBuildNew<btsGroundBuildHeightfieldLayerSet>(BTS_GROUND_BUILD_ALLOC_PERM);
}

void btsGroundBuildFreeHeightfieldLayerSet(btsGroundBuildHeightfieldLayerSet* layerSet)
{
	btsGroundBuildDelete(layerSet);
}

btsGroundBuildHeightfieldLayerSet::btsGroundBuildHeightfieldLayerSet()
: layers()
, nlayers()
{
}

btsGroundBuildHeightfieldLayerSet::~btsGroundBuildHeightfieldLayerSet()
{
	for (int i = 0; i < nlayers; ++i)
	{
		btsGroundBuildFree(layers[i].heights);
		btsGroundBuildFree(layers[i].areas);
		btsGroundBuildFree(layers[i].cons);
	}
	btsGroundBuildFree(layers);
}


btsGroundBuildContourSet* btsGroundBuildAllocContourSet()
{
	return btsGroundBuildNew<btsGroundBuildContourSet>(BTS_GROUND_BUILD_ALLOC_PERM);
}

void btsGroundBuildFreeContourSet(btsGroundBuildContourSet* contourSet)
{
	btsGroundBuildDelete(contourSet);
}

btsGroundBuildContourSet::btsGroundBuildContourSet()
: conts()
, nconts()
, bmin()
, bmax()
, cs()
, ch()
, width()
, height()
, borderSize()
, maxError()
{
}

btsGroundBuildContourSet::~btsGroundBuildContourSet()
{
	for (int i = 0; i < nconts; ++i)
	{
		btsGroundBuildFree(conts[i].verts);
		btsGroundBuildFree(conts[i].rverts);
	}
	btsGroundBuildFree(conts);
}

btsGroundBuildPolyMesh* btsGroundBuildAllocPolyMesh()
{
	return btsGroundBuildNew<btsGroundBuildPolyMesh>(BTS_GROUND_BUILD_ALLOC_PERM);
}

void btsGroundBuildFreePolyMesh(btsGroundBuildPolyMesh* polyMesh)
{
	btsGroundBuildDelete(polyMesh);
}

btsGroundBuildPolyMesh::btsGroundBuildPolyMesh()
: verts()
, polys()
, regs()
, flags()
, areas()
, nverts()
, npolys()
, maxpolys()
, nvp()
, bmin()
, bmax()
, cs()
, ch()
, borderSize()
, maxEdgeError()
{
}

btsGroundBuildPolyMesh::~btsGroundBuildPolyMesh()
{
	btsGroundBuildFree(verts);
	btsGroundBuildFree(polys);
	btsGroundBuildFree(regs);
	btsGroundBuildFree(flags);
	btsGroundBuildFree(areas);
}

btsGroundBuildPolyMeshDetail* btsGroundBuildAllocPolyMeshDetail()
{
	return btsGroundBuildNew<btsGroundBuildPolyMeshDetail>(BTS_GROUND_BUILD_ALLOC_PERM);
}

void btsGroundBuildFreePolyMeshDetail(btsGroundBuildPolyMeshDetail* detailMesh)
{
	if (detailMesh == nullptr)
	{
		return;
	}
	btsGroundBuildFree(detailMesh->meshes);
	btsGroundBuildFree(detailMesh->verts);
	btsGroundBuildFree(detailMesh->tris);
	btsGroundBuildFree(detailMesh);
}

btsGroundBuildPolyMeshDetail::btsGroundBuildPolyMeshDetail()
: meshes()
, verts()
, tris()
, nmeshes()
, nverts()
, ntris()
{
}

void btsGroundBuildCalcBounds(const float* verts, int numVerts, float* minBounds, float* maxBounds)
{
	// Calculate bounding box.
	btsGroundBuildVcopy(minBounds, verts);
	btsGroundBuildVcopy(maxBounds, verts);
	for (int i = 1; i < numVerts; ++i)
	{
		const float* v = btsGroundBuildTupleAt(verts, i, 3);
		btsGroundBuildVmin(minBounds, v);
		btsGroundBuildVmax(maxBounds, v);
	}
}

void btsGroundBuildCalcGridSize(const float* minBounds, const float* maxBounds, const float cellSize, int* sizeX, int* sizeZ)
{
	*sizeX = static_cast<int>(std::lround((maxBounds[0] - minBounds[0]) / cellSize));
	*sizeZ = static_cast<int>(std::lround((maxBounds[2] - minBounds[2]) / cellSize));
}

bool btsGroundBuildCreateHeightfield(btsGroundBuildContext* context, btsGroundBuildHeightfield& heightfield, int sizeX, int sizeZ,
                         const float* minBounds, const float* maxBounds,
                         float cellSize, float cellHeight)
{
	btsGroundBuildIgnoreUnused(context);

	heightfield.width = sizeX;
	heightfield.height = sizeZ;
	btsGroundBuildVcopy(heightfield.bmin, minBounds);
	btsGroundBuildVcopy(heightfield.bmax, maxBounds);
	heightfield.cs = cellSize;
	heightfield.ch = cellHeight;
	const std::size_t cellCount = static_cast<std::size_t>(heightfield.width)
		* static_cast<std::size_t>(heightfield.height);
	heightfield.spans = static_cast<btsGroundBuildSpan**>(btsGroundBuildAlloc(sizeof(btsGroundBuildSpan*) * cellCount, BTS_GROUND_BUILD_ALLOC_PERM));
	if (!heightfield.spans)
	{
		return false;
	}
	std::fill_n(heightfield.spans, cellCount, nullptr);
	return true;
}

void btsGroundBuildMarkWalkableTriangles(btsGroundBuildContext* context, const float walkableSlopeAngle,
                             const float* verts, const int numVerts,
                             const int* tris, const int numTris,
                             unsigned char* triAreaIDs)
{
	btsGroundBuildIgnoreUnused(context);
	btsGroundBuildIgnoreUnused(numVerts);

	const float walkableThr = std::cos(walkableSlopeAngle / 180.0F * BTS_GROUND_BUILD_PI);

	float norm[3]{};

	for (int i = 0; i < numTris; ++i)
	{
		const int* tri = btsGroundBuildTupleAt(tris, i, 3);
		calcTriNormal(btsGroundBuildTupleAt(verts, tri[0], 3),
			btsGroundBuildTupleAt(verts, tri[1], 3),
			btsGroundBuildTupleAt(verts, tri[2], 3), norm);
		// Check if the face is walkable.
		if (norm[1] > walkableThr)
		{
			triAreaIDs[i] = BTS_GROUND_BUILD_WALKABLE_AREA;
		}
	}
}

void btsGroundBuildClearUnwalkableTriangles(btsGroundBuildContext* context, const float walkableSlopeAngle,
                                const float* verts, int numVerts,
                                const int* tris, int numTris,
                                unsigned char* triAreaIDs)
{
	btsGroundBuildIgnoreUnused(context);
	btsGroundBuildIgnoreUnused(numVerts);

	// The minimum Y value for a face normal of a triangle with a walkable slope.
	const float walkableLimitY = std::cos(walkableSlopeAngle / 180.0F * BTS_GROUND_BUILD_PI);

	float faceNormal[3]{};
	for (int i = 0; i < numTris; ++i)
	{
		const int* tri = btsGroundBuildTupleAt(tris, i, 3);
		calcTriNormal(btsGroundBuildTupleAt(verts, tri[0], 3),
			btsGroundBuildTupleAt(verts, tri[1], 3),
			btsGroundBuildTupleAt(verts, tri[2], 3), faceNormal);
		// Check if the face is walkable.
		if (faceNormal[1] <= walkableLimitY)
		{
			triAreaIDs[i] = BTS_GROUND_BUILD_NULL_AREA;
		}
	}
}

int btsGroundBuildGetHeightFieldSpanCount(btsGroundBuildContext* context, const btsGroundBuildHeightfield& heightfield)
{
	btsGroundBuildIgnoreUnused(context);

	const int numCols = heightfield.width * heightfield.height;
	int spanCount = 0;
	for (int columnIndex = 0; columnIndex < numCols; ++columnIndex)
	{
		for (btsGroundBuildSpan* span = heightfield.spans[columnIndex]; span != nullptr; span = span->next)
		{
			if (span->area != BTS_GROUND_BUILD_NULL_AREA)
			{
				spanCount++;
			}
		}
	}
	return spanCount;
}

bool btsGroundBuildBuildCompactHeightfield(btsGroundBuildContext* context, const int walkableHeight, const int walkableClimb,
                               const btsGroundBuildHeightfield& heightfield, btsGroundBuildCompactHeightfield& compactHeightfield)
{
	btsGroundBuildAssert(context);

	btsGroundBuildScopedTimer timer(context, BTS_GROUND_BUILD_TIMER_BUILD_COMPACTHEIGHTFIELD);

	const int xSize = heightfield.width;
	const int zSize = heightfield.height;
	const int spanCount = btsGroundBuildGetHeightFieldSpanCount(context, heightfield);

	// Fill in header.
	compactHeightfield.width = xSize;
	compactHeightfield.height = zSize;
	compactHeightfield.spanCount = spanCount;
	compactHeightfield.walkableHeight = walkableHeight;
	compactHeightfield.walkableClimb = walkableClimb;
	compactHeightfield.maxRegions = 0;
	btsGroundBuildVcopy(compactHeightfield.bmin, heightfield.bmin);
	btsGroundBuildVcopy(compactHeightfield.bmax, heightfield.bmax);
	compactHeightfield.bmax[1] += static_cast<float>(walkableHeight) * heightfield.ch;
	compactHeightfield.cs = heightfield.cs;
	compactHeightfield.ch = heightfield.ch;
	compactHeightfield.cells = static_cast<btsGroundBuildCompactCell*>(btsGroundBuildAlloc(sizeof(btsGroundBuildCompactCell) * xSize * zSize, BTS_GROUND_BUILD_ALLOC_PERM));
	if (!compactHeightfield.cells)
	{
		context->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildCompactHeightfield: Out of memory 'chf.cells' (%d)", xSize * zSize);
		return false;
	}
	memset(compactHeightfield.cells, 0, sizeof(btsGroundBuildCompactCell) * xSize * zSize);
	compactHeightfield.spans = static_cast<btsGroundBuildCompactSpan*>(btsGroundBuildAlloc(sizeof(btsGroundBuildCompactSpan) * spanCount, BTS_GROUND_BUILD_ALLOC_PERM));
	if (!compactHeightfield.spans)
	{
		context->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildCompactHeightfield: Out of memory 'chf.spans' (%d)", spanCount);
		return false;
	}
	memset(compactHeightfield.spans, 0, sizeof(btsGroundBuildCompactSpan) * spanCount);
	compactHeightfield.areas = static_cast<unsigned char*>(btsGroundBuildAlloc(sizeof(unsigned char) * spanCount, BTS_GROUND_BUILD_ALLOC_PERM));
	if (!compactHeightfield.areas)
	{
		context->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildCompactHeightfield: Out of memory 'chf.areas' (%d)", spanCount);
		return false;
	}
	memset(compactHeightfield.areas, BTS_GROUND_BUILD_NULL_AREA, sizeof(unsigned char) * spanCount);

	const int MAX_HEIGHT = 0xffff;

	// Fill in cells and spans.
	int currentCellIndex = 0;
	const int numColumns = xSize * zSize;
	for (int columnIndex = 0; columnIndex < numColumns; ++columnIndex)
	{
		const btsGroundBuildSpan* span = heightfield.spans[columnIndex];
			
		// If there are no spans at this cell, just leave the data to index=0, count=0.
		if (span == nullptr)
		{
			continue;
		}
			
		btsGroundBuildCompactCell& cell = compactHeightfield.cells[columnIndex];
		cell.index = currentCellIndex;
		cell.count = 0;

		for (; span != nullptr; span = span->next)
		{
			if (span->area != BTS_GROUND_BUILD_NULL_AREA)
			{
				const int bot = static_cast<int>(span->smax);
				const int top = span->next ? static_cast<int>(span->next->smin) : MAX_HEIGHT;
                compactHeightfield.spans[currentCellIndex].y =
                    static_cast<unsigned short>(btsGroundBuildClamp(bot, 0, 0xffff));
                compactHeightfield.spans[currentCellIndex].h =
                    static_cast<unsigned char>(btsGroundBuildClamp(top - bot, 0, 0xff));
                compactHeightfield.areas[currentCellIndex] = span->area;
				currentCellIndex++;
				cell.count++;
			}
		}
	}
	
	// Find neighbour connections.
	const int MAX_LAYERS = BTS_GROUND_BUILD_NOT_CONNECTED - 1;
	int maxLayerIndex = 0;
	const int zStride = xSize; // for readability
	for (int z = 0; z < zSize; ++z)
	{
		for (int x = 0; x < xSize; ++x)
		{
			const btsGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
			for (int i = static_cast<int>(cell.index), ni = (cell.index + cell.count); i < ni; ++i)
			{
				btsGroundBuildCompactSpan& span = compactHeightfield.spans[i];

				for (int dir = 0; dir < 4; ++dir)
				{
					btsGroundBuildSetCon(span, dir, BTS_GROUND_BUILD_NOT_CONNECTED);
					const int neighborX = x + btsGroundBuildGetDirOffsetX(dir);
					const int neighborZ = z + btsGroundBuildGetDirOffsetZ(dir);
					// First check that the neighbour cell is in bounds.
					if (neighborX < 0 || neighborZ < 0 || neighborX >= xSize || neighborZ >= zSize)
					{
						continue;
					}

					// Iterate over all neighbour spans and check if any of the is
					// accessible from current cell.
					const btsGroundBuildCompactCell& neighborCell = compactHeightfield.cells[neighborX + neighborZ * zStride];
					for (int k = static_cast<int>(neighborCell.index), nk = (neighborCell.index + neighborCell.count); k < nk; ++k)
					{
						const btsGroundBuildCompactSpan& neighborSpan = compactHeightfield.spans[k];
						const int bot = btsGroundBuildMax(span.y, neighborSpan.y);
						const int top = btsGroundBuildMin(span.y + span.h, neighborSpan.y + neighborSpan.h);

						// Check that the gap between the spans is walkable,
						// and that the climb height between the gaps is not too high.
						if ((top - bot) >= walkableHeight && btsGroundBuildAbs(static_cast<int>(neighborSpan.y) - static_cast<int>(span.y)) <= walkableClimb)
						{
							// Mark direction as walkable.
							const int layerIndex = k - static_cast<int>(neighborCell.index);
							if (layerIndex < 0 || layerIndex > MAX_LAYERS)
							{
								maxLayerIndex = btsGroundBuildMax(maxLayerIndex, layerIndex);
								continue;
							}
							btsGroundBuildSetCon(span, dir, layerIndex);
							break;
						}
					}
				}
			}
		}
	}

	if (maxLayerIndex > MAX_LAYERS)
	{
		context->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildCompactHeightfield: Heightfield has too many layers %d (max: %d)",
		         maxLayerIndex, MAX_LAYERS);
	}

	return true;
}
