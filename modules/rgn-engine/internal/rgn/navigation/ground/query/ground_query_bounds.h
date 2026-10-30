#ifndef RGN_GROUND_QUERY_BOUNDS_H
#define RGN_GROUND_QUERY_BOUNDS_H

#include "ground_query_common.h"
#include "ground_query_mesh.h"

#include <limits>

// Bounds of one valid ordinary polygon include its unique detail vertices, as
// does the BV-tree producer. Both accelerated and linear traversal must cover
// the same surface envelope, including height extrema absent from coarse corners.
// O(V+D) time for V coarse/D unique detail vertices, O(1) space, no allocation,
// callback or retention. Tile/index/storage validity is the existing mesh contract.
inline void rgnGroundQueryPolygonBounds(const rgnGroundQueryMeshTile* tile, int index,
                                       float* minimum, float* maximum)
{
	const rgnGroundQueryPoly& polygon = tile->polys[index];
	const float* vertex = rgnGroundQueryTupleAt(tile->verts, polygon.verts[0], 3);
	rgnGroundQueryVcopy(minimum, vertex);
	rgnGroundQueryVcopy(maximum, vertex);
	for (int vertexIndex = 1; vertexIndex < polygon.vertCount; ++vertexIndex) {
		vertex = rgnGroundQueryTupleAt(tile->verts, polygon.verts[vertexIndex], 3);
		rgnGroundQueryVmin(minimum, vertex);
		rgnGroundQueryVmax(maximum, vertex);
	}
	if (tile->detailMeshes && tile->detailMeshes[index].vertCount > 0) {
		const rgnGroundQueryPolyDetail& detail = tile->detailMeshes[index];
		const float* vertices = rgnGroundQueryTupleAt(tile->detailVerts, detail.vertBase, 3);
		for (int vertexIndex = 0; vertexIndex < detail.vertCount; ++vertexIndex) {
			vertex = rgnGroundQueryTupleAt(vertices, vertexIndex, 3);
			rgnGroundQueryVmin(minimum, vertex);
			rgnGroundQueryVmax(maximum, vertex);
		}
	}
}

// Synchronous capability check for the existing uint16 BV-tree accelerator.
// Preserve binary32 clipping, multiplication, outward rounding and parity for
// representable boxes. A large projection envelope can exceed the encoding even
// when every polygon coordinate fits. Refuse BEFORE casting; never wrap, saturate
// the physical query box or mutate output on refusal. NaN/infinity also fail the
// range comparisons. The caller then uses its existing exact float-bounds visitor.
// O(1) time/auxiliary space, no callbacks, allocation or retained state; this is
// correctness validation, not an asymptotic optimization or a user tolerance.
[[nodiscard]] inline bool rgnGroundQueryTryQuantizeTileBounds(const rgnGroundQueryMeshTile* tile,
											 const float* queryMinimum,
											 const float* queryMaximum,
											 unsigned short* minimum,
											 unsigned short* maximum)
{
	const float* tileMinimum = tile->header->bmin;
	const float* tileMaximum = tile->header->bmax;
	const float factor = tile->header->bvQuantFactor;
	constexpr float encodingEnd = static_cast<float>(std::numeric_limits<unsigned short>::max()) + 1.F;
	unsigned short candidateMinimum[3]{}, candidateMaximum[3]{};
	for (int axis = 0; axis < 3; ++axis)
	{
		const float clippedMinimum =
			rgnGroundQueryClamp(queryMinimum[axis], tileMinimum[axis], tileMaximum[axis])
			- tileMinimum[axis];
		const float clippedMaximum =
			rgnGroundQueryClamp(queryMaximum[axis], tileMinimum[axis], tileMaximum[axis])
			- tileMinimum[axis];
		const float lower = factor * clippedMinimum;
		const float upper = factor * clippedMaximum + 1;
		const bool representable = lower >= 0.F && lower < encodingEnd
		                           && upper >= 0.F && upper < encodingEnd;
		if (!representable)
			return false;
		candidateMinimum[axis] = static_cast<unsigned short>(lower) & 0xfffe;
		candidateMaximum[axis] = static_cast<unsigned short>(upper) | 1;
	}
	for (int axis = 0; axis < 3; ++axis) {
		minimum[axis] = candidateMinimum[axis];
		maximum[axis] = candidateMaximum[axis];
	}
	return true;
}

#endif // RGN_GROUND_QUERY_BOUNDS_H
